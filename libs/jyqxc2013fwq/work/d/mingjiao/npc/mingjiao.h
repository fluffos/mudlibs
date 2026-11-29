// MingJiao.h for all npc of mingjiao
#include <ansi.h>
void greeting(object me, object ob)
{
	if (!ob || !me || environment(ob) != environment(me)) return;
	if ( ob->query("party") && ob->query("party/party_name") == HIG "明教" NOR )
	{
	if ( ob->query("party")["level"] >= me->query("level"))
		message_vision("$N对$n躬身行礼，说道："+me->query("title")+me->query("name")
			+"，参见"+ob->query("party")["rank"]+ob->query("name")+"！\n", me, ob );
	else
message_vision("$n对$N躬身行礼，说道：“"+ob->query("party")["rank"]+ob->query("name")+"，参见"+me->query("title")+me->query("name")+"！”\n", me, ob );
	}
}
