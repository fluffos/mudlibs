#!/usr/bin/env python3
"""Collect GA4 + Google Search Console SEO metrics and track hourly deltas.

Designed to run via:
  /home/sunyc/.local/bin/uvx --from mcp-search-console python \
      /home/sunyc/src/mudlib/scripts/seo_metrics_snapshot.py

Authenticates read-only using ~/.config/gsc/service_account_credentials.json
against GA4 property properties/567412681 (G-DZL36HE5PY) and Search Console
property sc-domain:fluffos.info, prints a concise report with deltas vs the
previous snapshot, and appends a JSON record to scratchpad/seo-metrics.jsonl.
"""

from __future__ import annotations

import argparse
import json
import sys
import urllib.error
import urllib.request
from datetime import date, datetime, timedelta, timezone
from pathlib import Path
from typing import Any

import google.auth.transport.requests
from google.oauth2 import service_account
from googleapiclient.discovery import build

REPO_ROOT = Path(__file__).resolve().parent.parent
DEFAULT_OUT = REPO_ROOT / "scratchpad" / "seo-metrics.jsonl"
DEFAULT_CREDS = Path.home() / ".config" / "gsc" / "service_account_credentials.json"

GA_PROPERTY = "properties/567412681"
GA_MEASUREMENT_ID = "G-DZL36HE5PY"
GSC_SITE = "sc-domain:fluffos.info"
MUDLIBS_ORIGIN = "https://mudlibs.fluffos.info"

CANARY_URLS = [
    f"{MUDLIBS_ORIGIN}/",
    f"{MUDLIBS_ORIGIN}/zh/",
    f"{MUDLIBS_ORIGIN}/discworld/",
    f"{MUDLIBS_ORIGIN}/ds386/",
    f"{MUDLIBS_ORIGIN}/lpmud245/",
    f"{MUDLIBS_ORIGIN}/lima/",
]

SCOPES = [
    "https://www.googleapis.com/auth/webmasters.readonly",
    "https://www.googleapis.com/auth/analytics.readonly",
]


def _ga_post(token: str, endpoint: str, body: dict[str, Any]) -> dict[str, Any]:
    url = f"https://analyticsdata.googleapis.com/v1beta/{GA_PROPERTY}:{endpoint}"
    req = urllib.request.Request(
        url,
        data=json.dumps(body).encode("utf-8"),
        headers={
            "Authorization": f"Bearer {token}",
            "Content-Type": "application/json",
        },
        method="POST",
    )
    try:
        with urllib.request.urlopen(req, timeout=25) as resp:
            return json.loads(resp.read().decode("utf-8"))
    except urllib.error.HTTPError as e:
        err = e.read().decode("utf-8", errors="replace")
        raise RuntimeError(f"GA4 {endpoint} HTTP {e.code}: {err}") from e


def _ga_metric_val(row: dict[str, Any] | None, idx: int, *, is_float: bool = False) -> int | float:
    if not row:
        return 0.0 if is_float else 0
    vals = row.get("metricValues") or []
    if idx >= len(vals):
        return 0.0 if is_float else 0
    raw = vals[idx].get("value") or "0"
    return float(raw) if is_float else int(float(raw))


def _ga_summary_report(token: str, start_date: str, end_date: str) -> dict[str, Any]:
    resp = _ga_post(
        token,
        "runReport",
        {
            "dateRanges": [{"startDate": start_date, "endDate": end_date}],
            "metrics": [
                {"name": "activeUsers"},
                {"name": "sessions"},
                {"name": "screenPageViews"},
                {"name": "engagementRate"},
            ],
        },
    )
    rows = resp.get("rows") or []
    r0 = rows[0] if rows else None
    return {
        "activeUsers": int(_ga_metric_val(r0, 0)),
        "sessions": int(_ga_metric_val(r0, 1)),
        "screenPageViews": int(_ga_metric_val(r0, 2)),
        "engagementRate": round(float(_ga_metric_val(r0, 3, is_float=True)), 4),
    }


def collect_ga4(token: str) -> dict[str, Any]:
    """Collect GA4 realtime (30m), 24h, and 7d traffic + top pages/sources."""
    rt = _ga_post(
        token,
        "runRealtimeReport",
        {
            "metrics": [{"name": "activeUsers"}, {"name": "screenPageViews"}],
            "dimensions": [{"name": "unifiedScreenName"}],
            "limit": 10,
        },
    )
    rt_rows = rt.get("rows") or []
    rt_totals = rt.get("totals") or []
    if rt_totals:
        rt_users = int(_ga_metric_val(rt_totals[0], 0))
        rt_views = int(_ga_metric_val(rt_totals[0], 1))
    else:
        rt_users = sum(int(_ga_metric_val(r, 0)) for r in rt_rows)
        rt_views = sum(int(_ga_metric_val(r, 1)) for r in rt_rows)
    rt_screens = [
        {
            "screen": (r.get("dimensionValues") or [{}])[0].get("value", ""),
            "activeUsers": int(_ga_metric_val(r, 0)),
            "screenPageViews": int(_ga_metric_val(r, 1)),
        }
        for r in rt_rows[:5]
    ]

    last_24h = _ga_summary_report(token, "yesterday", "today")
    last_7d = _ga_summary_report(token, "7daysAgo", "today")

    host_resp = _ga_post(
        token,
        "runReport",
        {
            "dateRanges": [{"startDate": "7daysAgo", "endDate": "today"}],
            "dimensions": [{"name": "hostName"}],
            "metrics": [
                {"name": "activeUsers"},
                {"name": "sessions"},
                {"name": "screenPageViews"},
            ],
            "orderBys": [{"metric": {"metricName": "screenPageViews"}, "desc": True}],
            "limit": 20,
        },
    )
    by_host = [
        {
            "host": (r.get("dimensionValues") or [{}])[0].get("value", ""),
            "users": int(_ga_metric_val(r, 0)),
            "sessions": int(_ga_metric_val(r, 1)),
            "views": int(_ga_metric_val(r, 2)),
        }
        for r in (host_resp.get("rows") or [])
    ]

    pages_resp = _ga_post(
        token,
        "runReport",
        {
            "dateRanges": [{"startDate": "7daysAgo", "endDate": "today"}],
            "dimensions": [{"name": "hostName"}, {"name": "pagePath"}],
            "metrics": [
                {"name": "screenPageViews"},
                {"name": "activeUsers"},
                {"name": "engagementRate"},
            ],
            "orderBys": [{"metric": {"metricName": "screenPageViews"}, "desc": True}],
            "limit": 100,
        },
    )
    all_page_rows = pages_resp.get("rows") or []
    mudlibs_views = next((h["views"] for h in by_host if h["host"] == "mudlibs.fluffos.info"), 0)
    play_resp = _ga_post(
        token,
        "runReport",
        {
            "dateRanges": [{"startDate": "7daysAgo", "endDate": "today"}],
            "dimensions": [{"name": "pagePath"}],
            "dimensionFilter": {
                "andGroup": {
                    "expressions": [
                        {"filter": {"fieldName": "hostName", "stringFilter": {"value": "mudlibs.fluffos.info"}}},
                        {"filter": {"fieldName": "pagePath", "stringFilter": {"matchType": "CONTAINS", "value": "/play"}}},
                    ]
                }
            },
            "metrics": [{"name": "screenPageViews"}],
            "limit": 500,
        },
    )
    play_views = sum(
        int(_ga_metric_val(r, 0))
        for r in (play_resp.get("rows") or [])
        if ((r.get("dimensionValues") or [{}])[0].get("value", "")).endswith(("/play.html", "/play"))
    )
    top_pages: list[dict[str, Any]] = []
    for i, r in enumerate(all_page_rows[:15]):
        dvs = r.get("dimensionValues") or []
        host = dvs[0].get("value", "") if len(dvs) > 0 else ""
        path = dvs[1].get("value", "") if len(dvs) > 1 else ""
        top_pages.append(
            {
                "host": host,
                "path": path,
                "views": int(_ga_metric_val(r, 0)),
                "users": int(_ga_metric_val(r, 1)),
                "engagementRate": round(float(_ga_metric_val(r, 2, is_float=True)), 4),
            }
        )

    src_resp = _ga_post(
        token,
        "runReport",
        {
            "dateRanges": [{"startDate": "7daysAgo", "endDate": "today"}],
            "dimensions": [
                {"name": "sessionDefaultChannelGroup"},
                {"name": "sessionSourceMedium"},
            ],
            "metrics": [{"name": "sessions"}, {"name": "activeUsers"}],
            "orderBys": [{"metric": {"metricName": "sessions"}, "desc": True}],
            "limit": 10,
        },
    )
    top_sources = [
        {
            "channel": (r.get("dimensionValues") or [{}])[0].get("value", ""),
            "sourceMedium": (r.get("dimensionValues") or [{}, {}])[1].get("value", ""),
            "sessions": int(_ga_metric_val(r, 0)),
            "users": int(_ga_metric_val(r, 1)),
        }
        for r in (src_resp.get("rows") or [])[:10]
    ]

    return {
        "property": GA_PROPERTY,
        "measurement_id": GA_MEASUREMENT_ID,
        "realtime_30m": {
            "activeUsers": rt_users,
            "screenPageViews": rt_views,
            "topScreens": rt_screens,
        },
        "last_24h": last_24h,
        "last_7d": last_7d,
        "play_share_7d": round(play_views / mudlibs_views, 4) if mudlibs_views > 0 else 0.0,
        "play_views_7d": play_views,
        "by_host_7d": by_host,
        "top_pages_7d": top_pages,
        "top_sources_7d": top_sources,
    }


def _gsc_query(
    sc: Any,
    start: date,
    end: date,
    *,
    dims: list[str] | None = None,
    contains_page: str | None = None,
    limit: int = 25,
) -> list[dict[str, Any]]:
    body: dict[str, Any] = {
        "startDate": start.isoformat(),
        "endDate": end.isoformat(),
        "rowLimit": limit,
        "dataState": "all",
    }
    if dims:
        body["dimensions"] = dims
    if contains_page:
        body["dimensionFilterGroups"] = [
            {
                "filters": [
                    {
                        "dimension": "page",
                        "operator": "contains",
                        "expression": contains_page,
                    }
                ]
            }
        ]
    resp = sc.searchanalytics().query(siteUrl=GSC_SITE, body=body).execute()
    return resp.get("rows") or []


def _gsc_totals(row_list: list[dict[str, Any]]) -> dict[str, Any]:
    if not row_list:
        return {"clicks": 0, "impressions": 0, "ctr": 0.0, "position": 0.0}
    r = row_list[0]
    return {
        "clicks": int(round(r.get("clicks", 0))),
        "impressions": int(round(r.get("impressions", 0))),
        "ctr": round(float(r.get("ctr", 0.0)), 4),
        "position": round(float(r.get("position", 0.0)), 2),
    }


def collect_gsc(sc: Any, *, inspect_urls: bool = True) -> dict[str, Any]:
    """Collect Search Console sitemaps, 28d vs prev 28d analytics, and inspections."""
    today = date.today()
    end_28 = today - timedelta(days=2)
    start_28 = end_28 - timedelta(days=27)
    prev_end = start_28 - timedelta(days=1)
    prev_start = prev_end - timedelta(days=27)
    start_14 = end_28 - timedelta(days=13)

    sm_resp = sc.sitemaps().list(siteUrl=GSC_SITE).execute()
    sitemaps = [
        {
            "path": s.get("path"),
            "lastSubmitted": s.get("lastSubmitted"),
            "lastDownloaded": s.get("lastDownloaded"),
            "isPending": s.get("isPending"),
            "warnings": s.get("warnings"),
            "errors": s.get("errors"),
            "contents": s.get("contents") or [],
        }
        for s in (sm_resp.get("sitemap") or [])
    ]

    periods = {
        "window_28d": f"{start_28.isoformat()}..{end_28.isoformat()}",
        "prev_28d": f"{prev_start.isoformat()}..{prev_end.isoformat()}",
        "overall_28d": _gsc_totals(_gsc_query(sc, start_28, end_28)),
        "overall_prev_28d": _gsc_totals(_gsc_query(sc, prev_start, prev_end)),
        "mudlibs_28d": _gsc_totals(
            _gsc_query(sc, start_28, end_28, contains_page="mudlibs.fluffos.info")
        ),
        "mudlibs_prev_28d": _gsc_totals(
            _gsc_query(sc, prev_start, prev_end, contains_page="mudlibs.fluffos.info")
        ),
        "www_28d": _gsc_totals(
            _gsc_query(sc, start_28, end_28, contains_page="www.fluffos.info")
        ),
        "www_prev_28d": _gsc_totals(
            _gsc_query(sc, prev_start, prev_end, contains_page="www.fluffos.info")
        ),
    }

    daily_rows = _gsc_query(
        sc, start_14, today, dims=["date"], contains_page="mudlibs.fluffos.info", limit=30
    )
    non_empty_days = [r for r in daily_rows if r.get("impressions", 0) > 0]
    latest_day = None
    if non_empty_days:
        latest = max(non_empty_days, key=lambda r: r["keys"][0])
        latest_day = {
            "date": latest["keys"][0],
            "clicks": int(round(latest.get("clicks", 0))),
            "impressions": int(round(latest.get("impressions", 0))),
            "position": round(float(latest.get("position", 0.0)), 2),
        }

    q_rows = _gsc_query(
        sc,
        start_28,
        end_28,
        dims=["query"],
        contains_page="mudlibs.fluffos.info",
        limit=500,
    )
    q_by_impr = sorted(
        q_rows, key=lambda r: (-r.get("impressions", 0), -r.get("clicks", 0))
    )
    top_queries = [
        {
            "query": r["keys"][0],
            "clicks": int(round(r.get("clicks", 0))),
            "impressions": int(round(r.get("impressions", 0))),
            "ctr": round(float(r.get("ctr", 0.0)), 4),
            "position": round(float(r.get("position", 0.0)), 2),
        }
        for r in q_by_impr[:15]
    ]
    low_ctr_opps = [
        {
            "query": r["keys"][0],
            "clicks": int(round(r.get("clicks", 0))),
            "impressions": int(round(r.get("impressions", 0))),
            "ctr": round(float(r.get("ctr", 0.0)), 4),
            "position": round(float(r.get("position", 0.0)), 2),
        }
        for r in q_by_impr
        if r.get("impressions", 0) >= 5
        and r.get("ctr", 0.0) < 0.05
        and r.get("position", 999.0) <= 25.0
    ][:15]

    p_rows = _gsc_query(
        sc,
        start_28,
        end_28,
        dims=["page"],
        contains_page="mudlibs.fluffos.info",
        limit=500,
    )
    p_sorted = sorted(
        p_rows, key=lambda r: (-r.get("clicks", 0), -r.get("impressions", 0))
    )
    top_pages = [
        {
            "url": r["keys"][0],
            "clicks": int(round(r.get("clicks", 0))),
            "impressions": int(round(r.get("impressions", 0))),
            "ctr": round(float(r.get("ctr", 0.0)), 4),
            "position": round(float(r.get("position", 0.0)), 2),
        }
        for r in p_sorted[:15]
    ]

    inspections: list[dict[str, Any]] = []
    if inspect_urls:
        for url in CANARY_URLS:
            try:
                res = (
                    sc.urlInspection()
                    .index()
                    .inspect(body={"inspectionUrl": url, "siteUrl": GSC_SITE})
                    .execute()
                )
                idx = res.get("inspectionResult", {}).get("indexStatusResult", {})
                inspections.append(
                    {
                        "url": url,
                        "verdict": idx.get("verdict"),
                        "coverageState": idx.get("coverageState"),
                        "lastCrawlTime": idx.get("lastCrawlTime"),
                        "googleCanonical": idx.get("googleCanonical"),
                        "sitemaps": idx.get("sitemap") or [],
                    }
                )
            except Exception as e:
                inspections.append({"url": url, "error": str(e)})

    return {
        "site": GSC_SITE,
        "sitemaps": sitemaps,
        "analytics": periods,
        "latest_mudlibs_date": latest_day,
        "top_mudlibs_queries_28d": top_queries,
        "low_ctr_opportunities_28d": low_ctr_opps,
        "top_mudlibs_pages_28d": top_pages,
        "canary_inspections": inspections,
    }


def load_previous_snapshot(path: Path) -> dict[str, Any] | None:
    if not path.is_file():
        return None
    last: str | None = None
    with path.open(encoding="utf-8") as f:
        for line in f:
            s = line.strip()
            if s:
                last = s
    if not last:
        return None
    try:
        return json.loads(last)
    except json.JSONDecodeError:
        return None


def _fmt_delta(cur: int | float, prev: int | float | None) -> str:
    if prev is None:
        return ""
    diff = cur - prev
    if isinstance(cur, float) or isinstance(prev, float):
        return f" ({diff:+.2f})"
    return f" ({diff:+d})"


def print_summary(snap: dict[str, Any], prev: dict[str, Any] | None) -> None:
    ga = snap["ga4"]
    prev_ga = (prev or {}).get("ga4") or {}
    gsc = snap["gsc"]
    prev_gsc = (prev or {}).get("gsc") or {}

    print(f"=== SEO METRICS SNAPSHOT ({snap['captured_at']}) ===")
    if prev:
        print(f"Compared against prior snapshot: {prev.get('captured_at')}")
    else:
        print("Baseline snapshot (no prior entry in history)")

    rt = ga["realtime_30m"]
    d24 = ga["last_24h"]
    d7 = ga["last_7d"]
    p24 = prev_ga.get("last_24h") or {}
    p7 = prev_ga.get("last_7d") or {}
    print(f"\n[GA4 {ga['measurement_id']} / {ga['property']}]")
    print(
        f"  Realtime (30m): activeUsers={rt['activeUsers']}  screenPageViews={rt['screenPageViews']}"
    )
    print(
        f"  Last 24h: users={d24['activeUsers']}{_fmt_delta(d24['activeUsers'], p24.get('activeUsers'))}  "
        f"sessions={d24['sessions']}{_fmt_delta(d24['sessions'], p24.get('sessions'))}  "
        f"views={d24['screenPageViews']}{_fmt_delta(d24['screenPageViews'], p24.get('screenPageViews'))}  "
        f"engRate={d24['engagementRate']*100:.1f}%"
    )
    print(
        f"  Last 7d:  users={d7['activeUsers']}{_fmt_delta(d7['activeUsers'], p7.get('activeUsers'))}  "
        f"sessions={d7['sessions']}{_fmt_delta(d7['sessions'], p7.get('sessions'))}  "
        f"views={d7['screenPageViews']}{_fmt_delta(d7['screenPageViews'], p7.get('screenPageViews'))}  "
        f"playShare={ga['play_share_7d']*100:.1f}% ({ga['play_views_7d']} play views)"
    )
    if ga.get("by_host_7d"):
        hosts = ", ".join(
            f"{h['host'] or '(none)'}: {h['users']}u/{h['sessions']}s/{h['views']}v"
            for h in ga["by_host_7d"]
        )
        print(f"  By host (7d): {hosts}")
    if ga["top_pages_7d"]:
        print("  Top GA4 pages (7d):")
        for row in ga["top_pages_7d"][:8]:
            prefix = row.get("host") or ""
            print(f"    {row['views']:5d} views  {row['users']:4d} users  {prefix}{row['path']}")
    if ga["top_sources_7d"]:
        print("  Top GA4 sources (7d):")
        for row in ga["top_sources_7d"][:6]:
            print(
                f"    {row['sessions']:5d} sess  {row['channel']} ({row['sourceMedium']})"
            )

    an = gsc["analytics"]
    pan = prev_gsc.get("analytics") or {}
    m28 = an["mudlibs_28d"]
    mp28 = an["mudlibs_prev_28d"]
    prev_m28 = pan.get("mudlibs_28d") or {}
    print(f"\n[Search Console {gsc['site']} ({an['window_28d']})]")
    print(
        f"  mudlibs 28d: clicks={m28['clicks']}{_fmt_delta(m28['clicks'], prev_m28.get('clicks'))} "
        f"(prior28d={mp28['clicks']})  "
        f"impr={m28['impressions']}{_fmt_delta(m28['impressions'], prev_m28.get('impressions'))} "
        f"(prior28d={mp28['impressions']})  "
        f"ctr={m28['ctr']*100:.2f}%  pos={m28['position']:.2f}"
    )
    w28 = an["www_28d"]
    print(
        f"  www     28d: clicks={w28['clicks']}  impr={w28['impressions']}  "
        f"ctr={w28['ctr']*100:.2f}%  pos={w28['position']:.2f}"
    )
    if gsc["latest_mudlibs_date"]:
        ld = gsc["latest_mudlibs_date"]
        print(
            f"  Latest GSC mudlibs day: {ld['date']} -> clicks={ld['clicks']} impr={ld['impressions']} pos={ld['position']:.2f}"
        )

    prev_sms = {s.get("path"): s for s in (prev_gsc.get("sitemaps") or [])}
    print("  Sitemaps:")
    for sm in gsc["sitemaps"]:
        ps = prev_sms.get(sm["path"]) or {}
        dl_chg = (
            " [DOWNLOAD UPDATED]"
            if ps and ps.get("lastDownloaded") != sm.get("lastDownloaded")
            else ""
        )
        print(
            f"    {sm['path']}: pending={sm['isPending']} lastSub={sm['lastSubmitted']} "
            f"lastDl={sm['lastDownloaded']} err={sm['errors']} warn={sm['warnings']}{dl_chg}"
        )

    if gsc["low_ctr_opportunities_28d"]:
        print("  Low-CTR query opportunities (28d, impr>=5, ctr<5%, pos<=25):")
        for q in gsc["low_ctr_opportunities_28d"][:10]:
            qtxt = q["query"] if len(q["query"]) <= 64 else q["query"][:61] + "..."
            print(
                f"    impr={q['impressions']:4d} clicks={q['clicks']:2d} ctr={q['ctr']*100:4.1f}% pos={q['position']:4.1f}  {qtxt}"
            )

    if gsc["canary_inspections"]:
        prev_insp = {
            c.get("url"): c for c in (prev_gsc.get("canary_inspections") or [])
        }
        print("  Canary URL inspections:")
        for c in gsc["canary_inspections"]:
            u = c["url"]
            pc = prev_insp.get(u) or {}
            chg = ""
            if pc and (
                pc.get("coverageState") != c.get("coverageState")
                or pc.get("lastCrawlTime") != c.get("lastCrawlTime")
            ):
                chg = f" [CHANGED from {pc.get('coverageState')} @ {pc.get('lastCrawlTime')}]"
            if "error" in c:
                print(f"    {u}: ERROR {c['error']}")
            else:
                print(
                    f"    {u}: {c.get('verdict')} ({c.get('coverageState')}) "
                    f"lastCrawl={c.get('lastCrawlTime')} sitemaps={len(c.get('sitemaps') or [])}{chg}"
                )


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--creds", type=Path, default=DEFAULT_CREDS)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    ap.add_argument(
        "--no-inspect",
        action="store_true",
        help="Skip GSC URL Inspection API calls",
    )
    ap.add_argument(
        "--no-append",
        action="store_true",
        help="Print metrics without appending to the JSONL log",
    )
    ap.add_argument(
        "--json",
        action="store_true",
        help="Print raw JSON snapshot instead of human summary",
    )
    args = ap.parse_args()

    if not args.creds.is_file():
        print(f"error: credentials file not found: {args.creds}", file=sys.stderr)
        return 2

    creds = service_account.Credentials.from_service_account_file(
        str(args.creds), scopes=SCOPES
    )
    creds.refresh(google.auth.transport.requests.Request())
    sc = build("searchconsole", "v1", credentials=creds, cache_discovery=False)

    snap = {
        "captured_at": datetime.now(timezone.utc).isoformat(),
        "ga4": collect_ga4(creds.token),
        "gsc": collect_gsc(sc, inspect_urls=not args.no_inspect),
    }

    prev = load_previous_snapshot(args.out)

    if not args.no_append:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        with args.out.open("a", encoding="utf-8") as f:
            f.write(json.dumps(snap, ensure_ascii=False, sort_keys=True) + "\n")

    if args.json:
        print(json.dumps(snap, indent=2, ensure_ascii=False, sort_keys=True))
    else:
        print_summary(snap, prev)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        sys.exit(130)
    except Exception as exc:  # noqa: BLE001
        print(f"error: {exc}", file=sys.stderr)
        sys.exit(1)
