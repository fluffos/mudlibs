
## WASM 修复摘要（迁移自 meta.json 的 group_note）

终极地狱2008完整版（REVIVE OF ULTRA HELL(BLOOD & MAGIC) FROM 1999.11.13，CDS 出品），和本次会话已经处理过的 'hell' 档案同属一个 Doing 血统家族——master.lpc/logind.lpc/named.lpc/versiond.lpc 结构几乎逐行一致。WASM 修复了：（1）经典的 §8.1 GBK 字节区间 is_chinese()（用 176-247/161-254 区间做 str[i..i+1] 字节对检查）重写成逐码点 0x4e00-0x9fff 检查；check_legal_name() 对应的、没有减半的 maxlen 界限修复成 maxlen/2，最小值从 2 改成 1。（2）master.lpc（adm/single/master.lpc）的 valid_read()/valid_write() 缺少标准的 'user == this_object()' 保护——两处都已加上。（3）§7.50 类的 is_killing(object) 对 is_killing(string id) 修复了 12 处呼叫点（kungfu/skill/*.lpc 的 suck/tan/zhua/hua 档案、clone/user/user.lpc、d/city/npc/guidao.lpc、cmds/std/ansuan.lpc、cmds/std/surrender.lpc）。（4）缺失的 log/nosave/ 目录导致 logon() 的第一次 log_file() 呼叫抛出'Wrong permissions for opening file /log/nosave/logon'，直接把每一个连线用户断线（'new_conn_handler: logon() ... has failed'）——已创建该目录，和 yxxcii 上见过的同一类 bug 一样，但这里是阻断启动的，不只是外观问题。（5）get_name() 里姓+名合并的最小长度检查（strlen(fname)<4，字节数翻倍）和 named.lpc 的 invalid_new_name() 滑动窗口近似名字去重（最小值 2→1，窗口切片 name[i..i+3]/name[i..i+5] → name[i..i+1]/name[i..i+2]，循环界限 l-4 → l-2，闸门 i+6<=l → i+3<=l）都修复成减半后的逐码点界限，和 hell 家族的先例完全一致——不修的话，单字姓氏和任何两字全名都会被拒绝为'太短'。（6）versiond.lpc 的 in_server()（通过 logind.lpc 在 logon() 里直接、未加保护的 VERSION_D->is_version_ok()/query_temp() 呼叫触达，所以即使它不在 adm/etc/preload 里，第一次连线时也会被编译）带有和 hell 的 versiond.lpc 一样真实、未掏空的 socket_create()/socket_bind() 呼叫——按照 AGENTS.md §7.52，把全部 13 个碰 socket 的函式（in_server、connect_server、clear_syn_info 里的 socket_close 循环、send_command、send_client_pending_msg、syn_finish 里的 socket_close、in_listen_callback、in_write_callback、in_close_callback、cmd_close、send_pending_msg、send_result、remove_connection 里的 socket_close）都掏空成 no-op/notify_fail，和 hell 的修复方式几乎一致。adm/daemons/ftpd.lpc 和 adm/daemons/network/dns_master.lpc 都处于休眠状态（在 adm/etc/preload 里被注释掉，只有带保护的巫师指令呼叫者）——保持原样。管理员账号播种：fluffos (admin) 加入 adm/etc/wizlist。注册流程在格式化前后都完整验证过（英文 id→y 确认→中文姓→中文名→管理员密码+确认→登录密码+确认→角色类型菜单（1-5，用的 5）→性别→进入世外桃源），管理员权限已通过'目前权限：(admin)'确认。这份档案的提示符会显示实时时钟（符合 AGENTS.md §8.3 第 1 条）——注册测试时用的是 --idle 0.3。LPC 格式化工具对全部 7287 个档案运行（写入 7258 个，1 个转档之前就存在的错误，28 个未改动）。没有 :: 父类呼叫拆分命中，没有 case 标签带尾随注释的候选，没有 CJK 重新加空格/转义损坏命中。

## §7.86 跨库扫描修复（留言板 `post` 崩溃）

- **`BULLETIN_BOARD` `inherit` + 多余 `replace_program()` 致命形状（AGENTS.md §7.86，`post` 命令崩溃）**：全档案 44 处命中，已删除多余的 `replace_program(...)` 调用（保留 `inherit`），逐文件保留原有行尾格式（CRLF/LF 按文件原样）。本次为跨库 §7.86 扫描修复（触发原因：该 bug 已在 6+ 个互不相关的血统家族独立确认，属于近乎普遍的拷贝粘贴模式），仅做编译检查（驱动干净启动、端口正常监听），未做完整 §10.7 深度游玩测试。

## 深度功能测试（§10.7，2026-08-08）

手足档案 `zjdywzb`（同一个 Doing/"hell" 血统家族）已经做过 §10.7 深挖，
发现并修复了 §7.88（`message()` 包装函数漏标 `varargs`）、§7.89（自带
`runtime_config.h` 索引错位）、§7.86（留言板 `post` 崩溃）。本次按照
"移植的修复仍需逐库验证"的项目惯例，逐条重新核实这三处在
`zjdy2008wzb` 自己代码里的实际形状，而不是直接照搬。

- **§7.86：已经在跨库扫描时修复过（见上一节），本次确认无遗漏**。
  全档案搜索 `inherit.*BOARD` 关系的 `.lpc`，没有任何一处还残留多余
  的 `replace_program()`；用巫师账号在"客店留言板"（`/d/beijing/
  kedian`）实测 `post board` 全流程顺利完成（"留言完毕"），`look
  board` 确认帖子正确显示作者与时间戳。

- **§7.89：代码形状与 `zjdywzb` 完全一致，已修复并 live 验证**。
  `include/runtime_config.h` 是同一份索引编号从零开始、和这个驱动
  版本真实内部枚举对不上的自带旧版头文件（`__MUD_PORT__` 等于
  `CFG_INT(0)`，但驱动实际的 `__MUD_PORT__` 编号完全不同）。换成驱
  动自带的权威版本（旧版备份为 `include/runtime_config.h.orig_
  zjdy2008wzb`），处理了两个仍在使用的孤儿符号：`__SAVE_BINARIES_
  DIR__`（`adm/daemons/versiond.lpc` 两处引用）别名成
  `__MUD_LIB_DIR__`；`__ADDR_SERVER_IP__`（`cmds/arch/config.lpc` 一
  行纯展示用的巫师 `config` 指令输出）直接删除这一行（这个驱动版本
  压根没有 addr_server 概念）。`__PORT__`（`adm/daemons/versiond.lpc`
  第 1468 行引用）不需要别名，这个驱动本身把它当编译期预定义常量。
  live 验证：修复前没有单独复现（直接先修好再测的），但修复后巫师
  账号 `fluffos` 反复重新连线、`look`、`goto`、`update` 全部正常，
  `adm/daemons/network/messaged.lpc` 编译干净（只有几行 `Unused
  local variable` 警告，没有任何 `socket_bind()` 类型错误）。

- **§7.88：代码形状和 `zjdywzb` 相同（`adm/simul_efun/message.lpc`
  的 `message()` 包装函数不是 `varargs`，但同一文件内 `message_
  vision()`/`message_combatd()` 等多处只传 3 个参数），但这次**没能
  在这份档案的当前驱动构建上实测复现崩溃**，与 `zjdywzb`/
  `yhwhpublicfi` 的确认结果不同，记录如下：为了严谨验证，先临时把
  `message()` 恢复成原始（无 `varargs`）版本，重启驱动，走完整条
  "register 邮箱 → decide → west 进桃源石屋 → out" 角色创建仪式（这
  条路径必定经过 `hua.lpc`（花铁干）`check_leave()` 里的 `message_
  vision()` 调用，以及 `entry.lpc`（世外桃源）`valid_leave()` 里另
  一处 2 参数的 `message_vision()` 调用——这两处都会让内部的
  `message()` 包装函数以 3 参数被呼叫），全程没有任何崩溃或行为异
  常，`debug.log` 里也没有出现 `Bad argument 4 to EFUN message()`。
  走读这个驱动构建（`~/src/fluffos/src/packages/core/efuns_main.cc`
  的 `f_message()`）发现原因：`efun::message()` 的第 4 参数
  （`exclude`）在 `num_arg==4` 分支下对 `T_NUMBER`（也就是缺失参数
  被静默填成的 `int(0)`）走的是 `default` 分支，直接把
  `avoid = &the_null_array` 当成"没有排除对象"处理，完全没有对第 4
  参数调用 `bad_argument()`——只有第 3 参数（`target`）在类型不对时
  才会报错。也就是说，`zjdywzb`/`yhwhpublicfi` 记录的那个具体崩溃文
  本（"Bad argument 4 to EFUN message() Expected: object, array, Got:
  int(0)."）在**这个驱动构建**上无法用同样的调用形状复现——保留
  `varargs` 修复（改回 `varargs void message(...) { efun::message(...,
  exclude || ({})); }`，和 `tell_room()` 已有写法一致）不会有任何副
  作用，是更严谨、更符合声明的写法，且完全对齐这个"hell"血统家族的
  既有修复先例，所以还是照做保留了，但**明确记录本次未能实测复现
  §7.88 描述的那个具体崩溃**，不算是本档案独立确认的第三个实例。

- **本次新发现，AGENTS.md §7.80 命中第二例（同一份 `eventd.lpc`
  文件，同一处 `[0..<3]` 切片）**：干净启动后 `debug.log` 里有
  `执行时段错误：*call_other() couldn't find object '/adm/daemons/
  event/emei.l'.`。走读 `adm/daemons/eventd.lpc` 的 `create()`：
  `event_name = map_array(event_name, (: $1[0..<3] :));` 想要去掉
  `.lpc`（4 个字符）后缀，但 `[0..<3]` 在这个驱动上只会丢弃 3-1=2
  个字符（`str[0..<n]` 保留 `len-n+1` 个字符，不是 `len-n`），实际
  把 `"emei.lpc"` 切成 `"emei.l"` 而不是 `"emei"`——`adm/daemons/
  event/` 目录下每一个事件档案都被切错，导致 `collect_all_event()`
  的 `(EVENT_DIR + event)->create_event()` 每次都打在一个不存在的
  路径上，整个事件系统从一开始就是静默失效的（被驱动的错误处理器
  拦下，不影响启动/注册/其它任何功能，纯粹是这一个子系统悄悄不工
  作）。这和 AGENTS.md §7.80（`nt1`'s `eventd.lpc`）是**字面同一个
  文件、同一处代码**——修复方式完全一致：`[0..<3]` → `[0..<5]`
  （`suffix_length + 1` = `4 + 1`）。修复并重启后，`debug.log` 里
  不再出现任何 `couldn't find object '.../event/...'` 类错误。

- **本次新发现，AGENTS.md §7.81 命中第三例（`inherit/misc/quest.
  lpc` 的 `set_information()` 参数类型过窄）**：`clone/quest/
  {capture,shen,deliver,search,supply,judge,explore,avoid}.lpc` 这
  8 个任务档案的 `register_information()` 都会呼叫 `set_information
  (NPC_NAME, (: ask_npc :))`，传一个闭包；但它们共同 `inherit` 的
  `inherit/misc/quest.lpc` 把自己的转发函数声明成 `void
  set_information(string key, string info)`——`info` 被错误地限制
  成 `string`，而它转发的目标 `adm/daemons/questd.lpc` 的真正版本
  签名是 `(object qob, string key, mixed info)`，本来就接受
  `mixed`。这个过窄的类型声明导致全部 8 个任务档案编译失败
  （`error: Bad type for argument 2 of set_information ( string vs
  function )`），`new("/clone/quest/xxx")` 之后拿到的是空程序对象，
  每个任务精灵的 `heart_beat()`/`start_quest()` 都会打出
  `*No program in object '/clone/quest/xxx'!`——整个随机任务生成子
  系统从存档转换之初就是静默失效的，没有任何启动或登录期间可见的
  症状。这和 AGENTS.md §7.81 记录的 `nt1`/`yhwhpublicfi` 两个先例
  一模一样（`yhwhpublicfi` 恰好也是同一个"hell"血统家族），修复同
  样是把 `info` 的类型从 `string` 拓宽成 `mixed`。live 验证：修复
  后用巫师账号对全部 8 个档案逐一执行 `update`，全部显示"成功！"，
  不再有任何 `Bad type for argument` 编译错误。

- **注册与角色创建**：完整走过"英文 id → y 确认 → 中文姓 → 中文名
  → 管理密码+确认 → 登录密码+确认 → 角色类型菜单(1-5) → 性别(m/f)"
  的整条流程，测试角色"陈小武"（`cxtestwzb`）；世外桃源 → 西入桃
  源石屋 → `out`（触发花铁干 `check_leave()`，天性变"阴险奸诈"）→
  阎罗殿 → `wash`（忘忧池洗天赋）→ `born 扬州人氏`，一次成功，正确
  落地 `/d/city/kedian`（客店），`score` 显示年龄十四岁、四项天赋、
  食物/饮水满格，完全正常。

- **战斗测试**：在"北大街"对"白驼山少庄主"欧阳克（`ouyang ke`，
  `attitude: friendly`，属性与新手角色量级接近）发起 `kill`，多回
  合拳脚攻防判定正常（命中、伤情提示、"半昏迷"预警），最终角色力
  竭"眼前一黑，接著什么也不知道了"（陷入昏迷，非死亡，精/气随后自
  动回满），全程无崩溃。

- **死亡/复活流程完整走通（比手足档案 `zjdywzb` 更进一步——那份档
  案受限于巫师 `call` 指令的 ACL 未能验证到底）**：巫师账号对
  `cxtestwzb` 使用 `smash` 指令（"一道闪电......正正劈中陈小武"），
  角色当场死亡，倒地留下"陈小武的尸体(Corpse)"，`debug.log` 编译了
  `d/death/npc/wgargoyle.lpc`（鬼门关"白无常"）。重新连线后角色变
  成鬼魂站在"鬼门关"，`wgargoyle.lpc` 的 `init()` 排除了
  `wizardp(previous_object())`（符合 AGENTS.md §10.7 第 6a 条描述
  的形状——但测试角色不是巫师，不受此排除影响），确认排定了
  `call_out("death_stage", 30, ob, 0)`。等待约 3 分钟（30 秒首次
  + 后续每 10 秒一次、12 个阶段的"白无常"对话轮次）后重新连线查
  看，角色已经被 `reincarnate()` 并正确送到 `REVIVE_ROOM`（"武庙"，
  岳王庙正殿），`score` 显示"你到目前为止总共到黑白无常那里串门一
  次。你最后一次是被陈管理用雷劈死了。"精/气条清空（死亡后的复活
  初始状态），全程没有任何 §7.68 类型的卡死或崩溃。

- **未测试**：门派拜师、商店购物、邮件系统；`debug.log` 里出现过两
  次 `Eval interrupted: object adm/single/master cost limit reached`
  / `Too long evaluation`，但都发生在本次测试对同一个巫师连线短时
  间内连续执行 8 条 `update` 指令（逐一重编译全部任务档案）期间，
  不是任何一次普通移动/指令触发的（没有在正常游玩流程——包括战斗、
  死亡复活、注册——中观察到过），判断是本次测试本身的高强度编译负
  载造成，不认定为 AGENTS.md §7.90 类的一般性 eval-cost 配置问题，
  留作观察记录。

- **管理员账号播种：本次发现 README 记录的"已播种"是过时/不准确
  的**——`data/login/f/`、`data/user/f/` 目录下之前完全没有
  `fluffos` 的存档文件，说明 WASM 阶段记录的注册从未真正落地（或
  存档在某次会话间丢失）。本次通过正常注册流程重新播种：
  `fluffos` / `Mud@2026`（管理密码 `Mud@2026Adm`），两个密码都被
  验证流程直接接受，未触发任何长度/格式限制变体；`/adm/etc/
  wizlist` 里原有的 `fluffos (admin)` 条目仍然有效，注册后立即通
  过 `look` 房间路径显示、`goto`、`update` 三重验证确认 `(admin)`
  权限生效。

- **§9 LPC 格式化工具本次未运行**：本次会话环境里没有可用的
  `node`/`npm`（`which node`/`npm` 均找不到），无法执行
  `format-corpus.mjs`。本次改动的 5 个文件（`adm/simul_efun/
  message.lpc`、`cmds/arch/config.lpc`、`include/runtime_config.h`、
  `inherit/misc/quest.lpc`、`adm/daemons/eventd.lpc`）都是手工做的
  外科手术式最小改动，逐行对照周围代码风格，风险较低，但仍留作已
  知欠账，下次有 `node` 可用的会话应补跑一次格式化再复核。

## 深度功能测试第四轮（§10.7 round-four，2026-08-19）

本轮任务：补测第三轮明确标记为"未测试"的三个系统——门派拜师、商
店购物、邮件系统；并对已经全库扫描完毕的几条 checklist（§7.90、
§7.111-§7.115）做一次本档案专属的抽查。**没有发现任何新的编程
bug**，三个系统里两个（拜师、购物）完整验证正常工作，第三个（邮
件）确认是这个"hell"血统家族项目本身就蓄意关闭的功能，不是本档
案独有的坏损。

**测试前置状况**：管理员账号 `fluffos` 的存档处于损坏的中间状
态——`data/login/f/fluffos.o` 存在（`purename` 是"浮浮"，明显是
一次未走完的注册残留），但 `data/user/f/fluffos.o` 完全不存在，
导致用 `fluffos` 连线会在 `logind.lpc` 的 `user->restore()` 失败
分支直接断线（"无法读取你的数据档案，您需要和巫师联系。"），且
这个档案的 `CONFIG_D->query_int("ask_recreate")` 返回假，连"是否
重新创造玩家"的补救提示都不会出现。判断是第三轮会话在" look/
goto/update 三重验证"之后没有让角色真正存过档（`obj/user.lpc` 的
存档很可能只在正常 `quit`/心跳周期性存档时触发，而不是巫师权限检
查本身需要的），随后如果那次会话是直接杀掉驱动进程结束的，新建的
角色存档就会跟着丢失——这本身可能是个值得未来注意的"角色数据只
在正常退出/心跳时落盘，异常关闭会丢刚创建的角色"式的存档可靠性
问题，但和本档案玩家实际测试无关，未展开处理。本轮临时在
`adm/etc/wizlist` 加了 `wztestfour (admin)`，通过正常注册流程重
新播种了一个可用的管理员测试角色，验证完毕后已经把 wizlist 恢复
原状、删除了 `wztestfour`/`fluffos` 的残留存档档案（`fluffos` 的
损坏 login 存档也一并清掉了，避免下一轮踩同一个坑）。

- **门派拜师（bai/apprentice）：完整验证正常工作**。走读
  `cmds/skill/apprentice.lpc`（`bai`/`apprentice` 指令的实现）确
  认调用链是 `apprentice.lpc` → NPC 的 `attempt_apprentice()` →
  （接受时）`recruit_apprentice()`/`assign_apprentice()`
  （`feature/apprentice.lpc`）。逐个走读了几个宗门的
  `attempt_apprentice()` 实现：`d/heimuya/npc/xiang.lpc`（向问天）
  直接拒收，`d/baituo/npc/{trainer,li}.lpc`（白驼山教练/李管家）
  门槛是"必须先天生就是欧阳世家出身"（`born_family` 检查，创角色
  时选择，不能后天拜入），这两处都是合理的内容级拒绝，不是 bug。
  找到 `kungfu/class/gaibang/{li-futou,qiu-wanjia}.lpc`（丐帮六袋
  弟子李斧头/邱五嘉）这类新手可达成的拜师入口——门槛只是
  `permit_recruit()`（没有叛师/没有已拜过其他门派）加性别检查，
  对一个全新注册的男性角色正好满足。用巫师 `goto /d/gaibang/
  underhs` 传送新角色到场，`bai li futou` 一次成功："你想要拜李
  斧头为师。" → "李斧头决定收你为弟子。" → "你跪了下来向李斧头恭
  恭敬敬地磕了四个响头，叫道：「师父！」" → "恭喜您成为丐帮的第
  二十代弟子。"，`family`/`title`/`recruit_apprentice()` 全部正
  确落地，机制完全正常。

- **商店购物（buy/sell）：完整验证正常工作，买卖双向都测了，货币
  找零精确无误**。`d/huashan/npc/xiaoer2.lpc`（山顶小店店小二，
  `inherit F_DEALER`）挂了 `buy`/`list` 指令。用巫师 `call /adm/
  daemons/moneyd->pay_player(<角色对象>, 5000)` 给测试角色发了
  50 两白银的启动资金（`call` 指令要求 `(arch)` 以上权限，本档案
  admin 账号满足），`list` 正确列出四样商品及单价（烤鸡腿每根
  八十文铜板等），`buy jitui` 成功买下一根烤鸡腿，`i` 确认库存
  正确增加、白银从五十两正确扣到四十九两（找零二十文铜钱，
  5000-80=4920=49两+20文，算术完全对得上）。又在 `d/huashan/
  shop` 买了一个牛皮酒袋（一两白银=100文，找零精确到九十文铜
  钱），带去 `d/beijing/dangpu`（当铺，`d/beijing/npc/
  dangpuzhang.lpc` 挂了 `sell`/`value` 指令）用 `sell jiudai` 卖
  掉，到手 70 文铜钱（100 文 × 70% 折价率，`feature/dealer.lpc`
  的 `do_sell()` 里 `MONEY_D->pay_player(this_player(), value *
  70 / 100)` 精确对应），`i` 确认铜钱从二十文正确增加到九十文。
  另外验证了 `do_sell()` 对不可回收物品的正确拒绝（`sell jitui`
  被拒"剩菜剩饭留给您自己用吧"，因为 `food_supply` 字段命中；
  `sell jinduan`/`sell shoes` 被拒"一文不值"，因为新手服装道具
  `value` 为 0）——这些都是设计内合理拒绝，不是 bug。

- **邮件系统：确认是这个"hell"血统家族项目本身蓄意关闭的功能，
  不是本档案独有的坏损，不作为 bug 处理**。`cmds/usr/mail.lpc`
  的 `main()` 第一行就是 `return notify_fail("此服务已经暂停。
  \n");`——在解析任何参数、进入任何 `input_to` 编辑流程之前就无
  条件拒绝，说明这是原始游戏运营方自己关掉的功能（中文提示"此服
  务已经暂停"读起来就是运营公告口吻，不像是移植过程中引入的坏
  损）。走读 `adm/daemons/maild.lpc` 确认底层 `queue_mail()` 面
  向的是真实 SMTP 外发邮件（收件地址必须是 `user@domain` 格式，
  `mail_from`/`mail_to` 都要求含 `@`），压根不是玩家对玩家的站内
  信——这个游戏没有独立的站内信/信箱系统，`clone/misc/letter.lpc`
  等"信件"档案只是任务道具，没有读写内容的逻辑。对照血统同源的
  `zjdywzb`/`hell` 两份档案，`cmds/usr/mail.lpc` 的这一行拒绝逐字
  节完全相同，确认这是这个"hell"家族项目级别的统一决定（很可能
  是原始运营者出于防止滥发垃圾邮件或者当时没配置真实 SMTP 服务
  器），和之前记录的 `ftpd.lpc`/`dns_master.lpc` 休眠状态属于同一
  类"刻意保持原样"的档案，不需要也不应该重新启用——启用与否是内
  容/策略决定，不是这次深挖任务该处理的编程 bug 范畴。

- **checklist 抽查（均已是全库扫描完毕的条目，本档案只做专属核
  实，未发现异常）**：
  - **§7.111**（`master.lpc` 的 `standard_trace()` `file_name
    (error["object"])` 崩溃）：`adm/single/master.lpc` 第 230
    行已经是 `error["object"] ? file_name(error["object"]) :
    "0"` 的三元保护写法，安全。
  - **§7.112**（`init()` 重连叠加 `call_out` 链）：
    `d/death/npc/{wgargoyle,bgargoyle}.lpc` 都已经用
    `query_temp("death_stage_active")`/`set_temp(...)`/
    `delete_temp(...)` 做了防重入闸门，和第三轮"死亡复活流程完
    整走通、无卡死"的实测结果一致。
  - **§7.113**（netdead 重连不恢复 `heart_beat`）：`adm/daemons/
    logind.lpc` 的 `reconnect()` 无条件呼叫 `user->reconnect()`，
    `clone/user/user.lpc` 的 `reconnect()` 里无条件
    `set_heart_beat(1)`——属于 AGENTS.md §7.113 记录的"批次二"
    45 库之一，本档案当时就已确认干净，本轮静态复查结论一致。
  - **§7.114**（`private` 修饰的 `input_to` 回调经 mixin 失效）：
    `feature/edit.lpc` 的 `input_line()` 没有 `private` 修饰符，
    不受影响——而且这次实测走过的"多行输入"路径（`bai`/`buy`/
    `sell` 都不需要多行编辑，但拜师确认、购物问答等交互全程响应
    正常，没有出现"第一行有效、后续行被吞"的症状），间接佐证这
    个档案确实不在 §7.114 名单里。
  - **§7.115**（`QUEST` 宏指向不存在的档案）：本档案的
    `include/quest.h`/`include/globals.h` 里 `QUEST_OB`（`/inherit/
    misc/quest`）、`QUEST_D`（`/adm/daemons/questd`）两个真正会被
    `call_other` 呼叫的宏对应的档案都真实存在（`work/inherit/
    misc/quest.lpc`、`work/adm/daemons/questd.lpc`），没有"单纯
    叫 `QUEST` 且指向缺失档案"的那种宏，不适用本条。
  - **§7.90**（eval-cost 配置）：`config.fluffos` 的 `maximum
    evaluation cost` 已经是 `5000000`（第三轮已修），本轮驱动干
    净启动 + 完整拜师/购物/多次巫师 `call`/`goto` 操作，全程
    `debug.log` 没有出现任何 `cost limit reached`/`Too long
    evaluation`，佐证了第三轮"那两次 eval-cost 报错是当时会话自
    己连续 8 条 `update` 造成的高强度负载，不是常规游玩会触发的
    一般性配置问题"的判断是站得住的，本轮没有推翻这个结论。

**清理**：临时的 `wztestfour` 管理员测试账号（存档 + wizlist 条
目）已经清理干净，损坏的 `fluffos` 残留登录存档也已删除；驱动测
试进程按 PID 正常 kill，未使用 `pkill -f`。

## §7.100 房间基类 replace_program() 扫尾修复（2026-08-19）

`ROOM` 宏（`/inherit/room/room`）在本档案 2,306 处房间文件的
`create()` 里紧跟 `inherit ROOM;` 之后又多余调用了一次
`replace_program(ROOM);`——和姊妹档案 `zjdywzb`/`zjdyzj`/`zjmudhell`
同一个 AGENTS.md §7.100 记录的休眠 bug（多余调用给对象打上永久
"pending replace"标记，对象一旦绑定任何闭包就会崩溃）。用
`fix_710_room.py`（二进制模式，只删除内容严格等于
`replace_program(ROOM);` 的独立行）扫过 `work/`，删除 2,305 处；剩
余 1 处是房间生成工具 `clone/misc/roommaker.lpc` 里
`str += "...replace_program(ROOM);..."` 的字符串拼接变体，手工改成
`str += "\n\tsetup();\n}\n";`。另有 17 处是转档之前已注释掉的 `//`
行，原样保留；`work/version/`（一份独立的 46 文件版本同步子树）和
`work/data/` 下都没有真实 `.lpc` 源码命中。`git diff --stat` 确认
2305 个文件各删 1 行 + roommaker.lpc 1 处字符串编辑，与脚本自报数
字吻合。修复后真实驱动干净启动（零新增编译错误、端口正常监听、
`debug.log` 无任何"cannot replace"/"cannot bind"行）；由于这份档案
先前的 `fluffos` 存档已被上一轮测试清理删除，重新走了一次完整注
册流程（`fluffos`/`浮浮云`/管理密码`Mud@2026Adm`/登录密码
`Mud@2026`/均衡型/男），确认"目前权限：(admin)"后 `look`/`goto`
两个曾经命中过这个 bug 的房间
（`d/mingjiao/shanlu3.lpc`、`d/guanwai/shanhaiguan.lpc`）/`quit`
全部正常，无回归。

## §7.30 uninitialized-mapping accessor sweep (2026-08-20)

Corpus-wide mechanical sweep of the `feature/skill.lpc` shared-lineage
bug (confirmed independently on `xiakexing2017`/`jqxz2015`/`haiyang2`
via round-four testing): 5 accessor(s) in this file returned a raw
never-initialized `mapping` instance variable (defaults to `int 0`,
not `([])`, until first assigned), crashing any unguarded
`keys()`/`sizeof()`/indexing caller for a fresh/untrained character.
Fixed at the accessor level (`mapp(x) ? x : ([])`) per the documented
remedy. Verified via `lpcc --batch` static compile check only (not a
live boot) as part of a large mechanical sweep; not individually
functionally re-tested live on this lib.

## 深度功能测试（§10.7，2026-10-04）— negative range ends

`scripts/lpc_fix_negative_ranges.py`: 8 line(s) in 2 file(s) count a range from the end with `<` (`x[a..-1]` -> `x[a..<1]`, `x[-2..]` -> `x[<2..]`; KB 06 §7.209). In this driver a negative constant end gave `""` / `({ })` and a negative start the whole value, so each of these returned the wrong slice; the compile warning `A negative constant as the second element of arr[x..y]` is gone from the files that compile. Range lvalues (`s[0..-1] = text`, the prepend idiom) are left alone. A paired compile of the changed files at HEAD and in the working tree showed no new error.

## 深度功能测试（§10.7，2026-10-05）— 房间列出的物件缺档时房间照常加载

房间基类 `inherit/room/room.lpc`：`make_inventory()` 用 `catch()` 包住 `new(file)`，做不出来就返回 0；`reset()` 的 `case 1:` 拿到 0 就跳过这一项（`if (!objectp(ob[list[i]])) break;`）。档案里没有的 NPC 或物品（或 `create()` 出错的物件）原先会让列出它的房间整个加载失败（`Bad argument 1 to environment()`，或对 0 的 `call_other()`），连带这个房间后面的区域；现在房间照常加载，只是少了那个物件，下次 `reset()` 再试（KB 05 §7.25；`scripts/lpc_resilient_room.py`、`scripts/lpc_room_reset_guard.py`）。
验证：探针（`scripts/lpc_room_reset_probe.py`：房间基类列出一个不存在的物件，再调用 `reset()`）HEAD 单件 崩溃、多件 崩溃，工作树 单件 OK、多件 OK。

## 深度功能测试（§10.7，2026-10-06）— 与 zhonghua2 同源的三处编译警告

- `include/npc/indian.lpc` 与 `masia.lpc` 共用全局名 `ma_sname`/`ma_pname`；两个头文件被同一个守护进程（`npcd` 等）一起包含时，后包含的印度名表覆盖马来名表，`generate_ma_name()` 生成的是印度名字。印度表改名 `in_sname`/`in_pname`（KB 04 §6.10）。
- `cmds/std/team/swear.lpc`：结义失败提示被多余的 `;` 截成两句，`fail` 只剩"……可惜现在有人不在，$N"，后半句"的提议只好作罢。"丢了；接回去。

验证：改动的文件和包含 `npc/indian` 的守护进程在 HEAD 与工作树分别加载（`scripts/lpc_listcheck.sh`，新进程），无回退。

## 深度功能测试（§10.7，2026-10-07）— 编译警告整理

`scripts/lpc_warnings.py zjdy2008wzb --fix` 加 `scripts/lpc_fix_no_effect.py --apply`，共改动 534 个 `.lpc` 和若干 `.h`。HEAD 与工作树分别加载（新进程）：532 -> 532 通过，无回退；改过的头文件的 128 个包含者 127 -> 127 通过。
手工（与 zjmudhell、zjdyzj 相同）：28 处 `Illegal to declare nosave function`——`include/globals.h` 的 `#define nosave nosave` 让扫描工具认不出这个关键字，手工改成 `protected`；`adm/daemons/natured.lpc` 的空语句 `lt[LT_MON];`、`adm/daemons/combatd.lpc` 和 `test.lpc` 的空语句 `your_temp["guarding"];` 删去。都不改变行为。

启动时警告 52 -> 0；新进程登录（新人物确认）正常。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查（同码收尾）

- 改动文件：cmds/wiz/who1.lpc 
- 与前几批同型：`youming.lpc` 空 `DEBUG` 宏改空函数；`who1.lpc` 孤立的分隔线字符串删去；`jing.lpc` 被分号截断的“惨叫一声，血流如注。”接回上一句；`_dashi.lpc` 三行只造不调的 `(: call_other, __FILE__, "…_name_skill", who :);` 改成注释（行为不变）。
- 载入无回退。

## 深度功能测试（§10.7，2026-10-12）：编译警告收尾

能编译的文件里的警告 3 -> 0（`lpc_warnings.py zjdy2008wzb` 重扫：7267 个文件可编译，剩下的诊断都在本来就编译不过的文件里）。与 zjdyzj 同码：zjdyzj 当天的修复（提交 15d40f6ba6a）改的 3 个文件在这里都是 token 级孪生，用 `lpc_twin_port.py adopt` 搬过来；ZJ 登录协议代码没有动。

**真问题：** `clone/misc/swmuding.lpc` 神木王鼎自己声明了一张 13 种毒虫的 `mapping insects`，可读表的是基类 `clone/misc/muding.lpc` 的函数，它们读的是基类那份普通木鼎表，叶子的表从来没用上。改名 `sw_insects`，在 `create()` 里赋给基类的 `insects`。

**其余：** `feature/food.lpc`、`feature/liquid.lpc` 的 `do_effect()` 改为 `varargs int do_effect(object me)` 并 `return 1;`，与 eat/drink 读取返回值的重载（`d/guanwai/obj/wan.lpc`、`d/xiakedao/obj/pigpart.h`）同型。

验证：改动文件、所有继承 F_FOOD/F_LIQUID 的物品、包含 `pigpart.h` 的文件、eat/drink 命令共 209 个对象，HEAD 与工作树各用新进程载入：206 -> 206 通过，regress 0；删除声明审计 0 项待看。209 个对象载入无回退。

## 负数伤害当作消耗（2026-10-15，KB 06 §7.241）

`receive_damage("neili", -52)`、`receive_damage("qi", -12)` 之类把 `add()` 的负数写进了 `receive_damage()`：本库 `feature/damage.lpc` 对负数伤害报错（或归零），练功/运功时报 `F_DAMAGE: 伤害值为负值` 或消耗失效。已改为正数伤害，内力/精力类改为 `add(type, -N)`（`scripts/lpc_fix_damage_calls.py`）：`/kungfu/skill/duanyun-fu`、`/kungfu/skill/feifeng-whip`。

## 转码吃掉的引号（2026-10-15，KB 03）

原档在右引号前有一个孤立的 GBK 前导字节，转 UTF-8 时连引号一起丢了（如 `return name + HIM "发作身亡了;`），字符串一直延续到后面，文件编译失败：`/inherit/condition/damo`。补回引号（`scripts/lpc_fix_eaten_quote.py`）。其中 `/inherit/condition/damo.lpc` 不能编译时，所有 `damo_*`（达摩）中毒状态都载入失败。

## `find_player()` 只认在世界里的身体（2026-10-15，KB 07 §8.26）

simul_efun 的 `filter_player()` 加上 `environment(ob)`：注册中途断线留下的、不在任何房间的身体不再被当成玩家，两个以上时 `find_player()` 不会再报 `The player(<id>) has existed in the world.`（wllz3 实测过的问题）。本库若注册流程不会留下带玩家 uid 的身体，这一改动不改变行为。

## 技能名拼错（2026-10-15，KB 06 §7.249）

`query_skill()` 里的技能名拼错了，或用的是本库改名前的旧名；本库没有这个技能，调用永远得 0：门槛（`< N` 就拒绝）永远过不去，相关功夫或绝招学不了、用不了；内功互斥（`> N` 就拒绝）从不生效；公式里这一项一直是 0。经汉字名（提示文字或中文名词典）或纯拼写差异（`_`/`-`、少一个连字符、相邻字母颠倒）核对后，改为本库的技能名（`scripts/lpc_fix_skill_typo.py`）：`choushui-zhang`→`chousui-zhang`（`chousui-zhang`）；`cuhixiao-jifa`→`chuixiao-jifa`（`xiaoao-jianghu`）；`lenyue-shengong`→`lengyue-shengong`（`lengyue-shengong`）；`matrial-cognize`→`martial-cognize`（`qiankun-danuoyi/nuoyi`）；`taiji-shengon`→`taiji-shengong`（`taiji-shengong`）。

## 技能名拼错：技能文件里拼错自己的名字（2026-10-15，KB 06 §7.249）

技能自己的文件（或它的绝招目录）里，`query_skill()` 读的是差一个字母的自己的名字，永远得 0：“基本功夫要高过本技能”之类的限制从不生效，按等级取招、计算伤害的那一项一直是 0。改为本技能的名字（`scripts/lpc_fix_skill_typo.py` 的 self 判据）：`shicheng-liulang`→`shicheng-liulong`（`shicheng-liulong`）；`xuanyuan-arror`→`xuanyuan-arrow`（`xuanyuan-arrow`）。

## 柔云步法「柔云纵」有时报错（2026-10-15，KB 06 §7.251）

`rouyun-steps/zong` 随机把人送到三个房间之一：精、精力已经扣了，“乘云而去了”也说了，送不过去时人留在战斗里并报错。第三个是巫师的测试房 `/u/deaner/test1`，库里没有；改为 `/d/city/guangchang`（hy、jym 等库原本就用这个）。

## family 映射内联取下标（2026-10-15，KB 05 §7.30）

`ob->query("family")["master_name"]`、`me->query("family")["family_name"]`（泥潭式为 `query("family", ob)[...]`）直接对门派映射取下标：没有门派的人（新玩家、叛师者、大多数 NPC）在 NPC 的打招呼和问话、绝招的门派判断、房间的 `valid_leave` 里报 `Value being indexed is zero`，而不是得到拒绝。1 处（1 个文件）改为 dbase 路径查询 `query("family/master_name")`：有门派时值相同，没有时得 0；原有的判断照常生效（`scripts/lpc_fix_family_index.py`）。给映射赋值的写法未动。

## `set_skill()` 遇到本库没有文件的武功不再抛错（2026-10-18，KB 06 §7.256）

`feature/skill.lpc` 里的 `set_skill()`、`map_skill()`、`prepare_skill()` 碰到没有武功文件的名字就 `error("F_SKILL: No such skill (…)")`，调用它们的 NPC `create()` 整个中断：NPC 载入不了，刷出它的房间也少一个人。本库目前没有对象设了缺失的武功；三处都改成 `return`：这一门武功不给、不映射，对象照常载入，只是少了它（缺的武功本身仍是内容缺口）。（`scripts/lpc_guard_set_skill.py`）

## 武功名拼错的 NPC（2026-10-19，KB 06 §7.258）

`set_skill("kunlun-shnfa", …)`、`map_skill("dodge", "shaolin-shnfa")` 这样的调用把武功名拼错了：本库没有这个武功文件，有的是拼对的那个。以前这种 NPC 在 `create()` 里报 `No such skill` 载入不了；武功缺失时跳过之后它们能载入，可是少了那门武功（`set_skill` 被跳过，`map_skill` 映射不到，门派弟子用普通轻功/拳脚）。按核对过的对照表改正，共 12 处、9 个文件：`changquana`→`changquan`（4 处）、`tiaji-jian`→`taiji-jian`（2 处）、`taiji-shenfong`→`taiji-shengong`（1 处）、`yan-fly`→`yanfly`（1 处）、`lingboweibu`→`lingbo-weibu`（1 处）、`jiahua-neigong`→`jiaohua-neigong`（1 处）、`zhoangnan-zhi`→`zhongnan-zhi`（1 处）、`jinggang-zhi`→`jingang-zhi`（1 处）。（`scripts/lpc_fix_skill_names.py`）

## set_name 的 id 参数传成字符串（2026-10-19，KB 06 §7.260）

`set_name("海口大碗", "bowl");` 把物品的 id 写成了字符串，本库的 `set_name(string name, string *id)` 要的是数组，驱动在编译时报 `Bad type for argument 2 of set_name ( string * vs string )`，整个物件载入不了；旧驱动不检查参数类型，字符串里照样找得到这个词，物品能用 id 称呼。改成 `({ "bowl" })`，共 2 个文件：`/d/baituo/npc/obj/bowl.lpc`、`/d/baituo/obj/bowl.lpc`。（`scripts/lpc_fix_set_name_id.py`）

## die_reason 的参数个数（2026-10-19，KB 04 §6.10）

`/kungfu/condition/damo_luanqi.lpc`、`/kungfu/condition/damo_shangshen.lpc` 里的 `string die_reason()` 覆盖了基类的 `die_reason(string name)`，驱动报 `Number of arguments to 'die_reason' disagrees with previous definition`。补上 `varargs`，调用处不用改；改后与 HEAD 逐个物件对比载入，没有退步。

## RANK_D 对 0 的称呼（2026-10-19，KB 06 §7.273）

`adm/daemons/rankd.lpc` 的 `query_respect()`、`query_rude()`、`query_self()`、`query_self_rude()` 里 4 个函数开头补上 `if (!objectp(ob)) ob = this_object();`。NPC 在 `create()` 里写 `"…" + RANK_D->query_respect(this_player()) + "…"`（`inquiry` 对话、`chat_msg`），驱动自己跑 `reset()` 时没有人在场，`this_player()` 是 0。旧驱动里 `0->query("age")` 返回 0，称呼走默认分支；新驱动直接报 `Bad argument 1 to EFUN call_other()`，房间的 `make_inventory()` 吞掉错误，被打死的 NPC 再也刷新不回来。用 `scripts/lpc_reach_census.py --walk` 找到（xkx100 的武当弟子、一灯、汴梁书生…）；修在守护程序里，不动 1,800 个 NPC 文件。

## 从 `work/` 里删掉 tar 的 `PaxHeader/` 记录（2026-10-19，KB 02 §2.2）

压缩包的制作者把 tar 的 pax 扩展头记录（`49 path = ...`、`20 ctime = ...`，每个不超过 262 字节）当成文件打进了包里，放在 `PaxHeader/` 目录（有的嵌套两层）。转换时 `.c` 结尾的被改名成 `.lpc`，在扫描里成了编译不过的“物件”。这些是元数据，不是 mudlib 内容：80 个文件从 `work/` 删除（`raw/` 里仍然有）。

## `x != "a" || x != "b"` 和 `x == "a" && x == "b"`：同一个值的比较链永远成立/永远不成立（2026-10-20，KB 06 §7.282）

`if (arg != "wan" || arg != "丸") return notify_fail(...)` 对任何 `arg` 都为真，`dir == "south" && dir == "north"` 永远为假：条件下面的守卫要么永远拦、要么永远不拦。作者要的是“既不是 A 也不是 B”（`&&`）或“是 A 或 B”（`||`）。`!=` 链的 `||` 改成 `&&`（仅当条件下面是 `return` 的拒绝/守卫），`==` 链的 `&&` 改成 `||`（`scripts/lpc_fix_cmp_chain.py`）。改动：`/d/mingjiao/shanmen.lpc`（1 处）。

## `member_array('/', str)` 改为 `strsrch(str, "/")`：字符字面量的 member_array 按字节搜索（2026-10-20，KB 06 §7.283）

`member_array('/', str)` 里的 `'/'` 是整数，驱动按 UTF-8 **字节**搜索，返回字节偏移（带第三个参数时起点也是字节）；最新的 FluffOS（923cdbc0）在字符串里有非 ASCII 文字时，对每个调用点警告一次（`Warning: member_array(int, string) searches BYTES`）。而 `str[0..idx-1]` 按字符切，中文字符串会在错误的位置截断。改为 `strsrch(str, "/")`（找不到同样返回 -1，按字符计数；`scripts/lpc_fix_member_array_char.py`，JSON 编码器等少数几处手改）。改动：`/cmds/arch/sameip.lpc`（1 处）。

## 登录密码超过 255 字节：`crypt()` 抛错（2026-10-20，KB 06 §7.294）

驱动的 `crypt()` 对超过 255 字节的密钥直接报错（`Error in crypt(), check your salt`），老驱动则按任意长度散列。在登录提示符下输入 256 字节以上的密码，密码检查那一行就抛错，连线停在一个裸的 `> ` 提示符上，登录走不完（`password` 指令的旧密码检查同样）；用 300 个 `x` 当参数的扫描发现的。`/adm/single/simul_efun.lpc` 里补了一个同名的 simul_efun `crypt(key, salt)`：只有超长的密钥才被截短（先截到 255 个字符，再逐字符截到 `sizeof(to_buffer(key)) <= 255`，限制按字节算，一个汉字占三个字节），再交给 `efun::crypt()`；普通密码原样散列，已存的密码散列不受影响（`scripts/lpc_add_sefun.py crypt`）。

## 目录读出后的后缀截取宽度（2026-10-20，KB 06 §7.296）

`.c` 改名成 `.lpc` 之后，`get_dir("*.lpc")` 读出的文件名还按两个字符截取（`$1[0..<3]`）：`baguadao.lpc` 变成 `baguadao.l`，用它拼出的路径加载不到对象（故事、战场、事件、帮助、自造物品数据、召唤列表等）。改成 `[0..<5]`（`scripts/lpc_fix_getdir_strip.py`）。改动：`/adm/daemons/storyd.lpc`（1 处）、`/adm/single/importer.lpc`（1 处）。

## `get_config(__MUD_PORT__)` 经旧版 `runtime_config.h` 得到字符串（2026-10-20，KB 06 §7.302）

本库的 `include/runtime_config.h` 是老 MudOS 的编号（整数设置从 15 起，本驱动从 256 起），`get_config(__MUD_PORT__)` 读到的是另一项设置（字符串），`(int)` 又只是编译期标注，于是 `socket_bind(fd, LOCAL_PORT())` 报 `Bad argument 2 to socket_bind()`，版本守护进程 `port = get_config(__MUD_PORT__) + VERSION_PORT` 是字符串相加。头文件自己的注释写明 `get_config(__MUD_PORT__) == __PORT__`，所以代码里的这个调用（连同外面的 `(int)` / `to_int()`）改成了驱动的预定义 `__PORT__`（`scripts/lpc_fix_mud_port.py`）。改动：`/include/getconfig.h`（1 处）、`/version/include/getconfig.h`（1 处）。

## NPC 的 `chat()` 在 `chat_msg` 为空数组时下标越界（2026-10-21，KB 06 §7.334）

NPC 基类的 `chat()` 是 `if (arrayp(msg = query(...))) { if (random(100) < chance) { rnd = random(sizeof(msg)); if (stringp(msg[rnd])) ...`，不检查列表是否为空。本库现有的 NPC 文件里没有字面写成空 `chat_msg` 的（扫描只认 `set("chat_msg", ({ }))`）；守卫挡的是运行时才为空的列表和以后新增的 NPC。在 `random(100) < chance` 前面加 `sizeof(msg) &&`（`scripts/lpc_fix_chat_empty.py`；`if (random(100) > chance) return 0;` 的写法是 `!sizeof(msg) ||`）。改动：`/inherit/char/npc.lpc`（共 1 个文件）。

## 注册到不存在函数的 `add_action`（2026-10-21，KB 06 §7.349）

`add_action("函数", "动词")` 绑定的函数，在对象本身、它包含的头文件、它继承的父类和继承它的子类里都没有定义（`scripts/lpc_scan_callout_targets.py` 静态解析，子类用传递闭包复核，`scripts/lpc_verify_handlers.py` 运行时 `function_exists()` 复核）。驱动从玩家最新的一条动作往回找，遇到这样的句子就报 `*Function for verb 'drop' not found.`，同一个动词的其他处理函数不再尝试（不是最新的一条就悄悄跳过）。删除了 5 条注册（4 个文件，`scripts/lpc_fix_dead_add_action.py`），动词留给别的处理函数：`/adm/npc/referee.lpc`（`do_halt`）、`/d/beijing/hg_w.lpc`（`do_body`）、`/d/tulong/yitian/npc/obj/ling2.lpc`（`do_du`）、`/inherit/misc/fboard.lpc`（`do_list`）。最多的函数名：`do_halt` 2 处、`do_body` 1 处、`do_du` 1 处、`do_list` 1 处。

## 对象路径里的 `..`：`new(__DIR__ "../obj/x")` 报 `Read access denied`（2026-10-22，KB 06 §7.351）

`__DIR__` 是当前文件所在目录（带结尾斜杠），`__DIR__ "../obj/x"` 就是 `/d/zhiye/npc/../obj/x`；驱动的 `legal_path()` 不接受带 `..` 的路径，`new()` / `load_object()` 直接抛 `*Read access denied.`（实测，`find_object()` 对它答 0）。走库自己的 `carry_object()` / 房间 `objects` 表的路径，库的基类会先规范化，能用；直接把路径交给 `new()` / `clone_object()` / `load_object()` / `move()` 的不行，调用到那一步才报错。改成规范化后的绝对路径（`scripts/lpc_fix_dotdot_dir.py --direct`）：`/d/wudang/npc/xiaocui.lpc`（`__DIR__ "../obj/nuerxiang"` → `"/d/wudang/obj/nuerxiang"`）。

## 调用了、但这个库自己的守护进程里没有的函数（2026-10-22，KB 06 §7.354）

`MACRO->函数()` 调用的函数在这个库的守护进程里不存在：`call_other()` 对不存在的函数不报错、只返回 0，所以这些功能（时间显示、昼夜事件、名字检查、价格文字……）一直没起作用。同一血统另一个库的同名守护进程里有这些函数，原文照抄到本库守护进程末尾（`scripts/lpc_port_function.py`；调用处传的参数个数、函数体用到的函数 / 全局变量 / 宏 / 字符串键都在本库里有，已核对；守护进程在 HEAD 和工作区都能加载，每个函数用固定参数各调用一次：HEAD 返回 0，现在返回正常的值）：`/adm/daemons/chinesed.lpc` ← hhsj：`find_skill()`（1 处调用）。

## 汉字按字节切片的老写法没有换成按字符：改法名 `"澄" + name[2..3]`、辈分判断 `name[0..1] == "澄"` 等 24 处（2026-10-22，KB 06 §7.360）

原档按字节算字符串区间（一个汉字 2 字节）：`name[2..3]` 是名字的第二个字，`name[0..1] == "澄"` 问名字是不是以「澄」开头。转成 UTF-8 之后，这个驱动的区间和 `strlen()` 都按字符算（`strlen("澄观")` 是 2，`"澄观"[0..1]` 是两个字），老算术原样留着、意思全变：拜入少林 / 武当 / 峨嵋等派的玩家被改成错误的法名（二字名 `张三` 变成一个字的 `澄`，更长的名字取到第三个字）；各派掌门的辈分判断（`name[0..1] == "澄"`）永远不成立；NPC 的称呼和提示里取到两个字而不是一个字。

本库 24 处（16 个文件）：拼名字的赋值 14 处、与汉字常量比较 9 处、`to_chinese()[..]` 1 处。例：`name[0..1]` → `name[0..0]`（`/kungfu/class/emei/tobebonze.h:40`）；`name[2..3]` → `name[1..1]`（`/kungfu/class/shaolin/cheng.h:164`）；`chk[0..1] == "你"` → `chk[0..0] == "你"`（`/adm/npc/ganjiang.lpc:542`）。`scripts/lpc_fix_gbk_slice.py` 把下标按字符重算（社区的 UTF-8 版 `xkx100utf8` 里就是同样的写法，作对照）；没有改的：截断（`name = name[0..7]`，现在最多 8 个字，只是放宽）、ASCII 的区间（`fname[0..3] == "room"`、`ctime(time())[4..19]`）和上下文看不出是汉字的区间。证明（`scripts/lpcc_eval.py`，bixiecanyang；其余各库是同一份文本）：让澄字辈掌门 `attempt_apprentice()` 一个名叫「张三」的访客，HEAD 的法名是 `慧`，改后是 `慧三`；抽样 28 个库的 HEAD / 工作树加载对比 0 退步。工具不幂等（`[0..3]` 折半得 `[0..1]`，又是对齐区间），改过的文件记在 `scripts/gbk_slice_converted.txt`，不要重跑。

## 长度检查按字节写，旁边的提示按汉字写：2 处（2026-10-22，KB 06 §7.362）

老档的 `strlen()` 数字节（一个汉字 2 字节），转成 UTF-8 后它数字符：提示写「必须是 2 到 6 个中文字」的检查还是 `strlen(name) < 4 || strlen(name) > 12`，于是两三个字的房名、帮会名、群名、聊天室名、称号被提示自己说允许的那句话拒绝，上限却是提示的两倍；留言板的标题检查 `i < 4 || i > 24 || i % 2` 还会拒绝所有奇数个字的标题（`post 你好吗`）。本库 2 处（1 个文件）：`if ((strlen(name) < 4) || (strlen(name) > 12)) {`（`/adm/npc/luban.lpc:1771`）。`scripts/lpc_fix_strlen_gate.py` 以提示为准：条件里每个 `strlen` 门槛都恰是提示所说数字的两倍才折半，存长度的变量（`i = strlen(arg);`）的门槛和 `|| i % 2` 奇偶项、其后循环的 `i % 2 == 0 &&` 一并处理；提示里有英文 / 字母 / 字节的不动。证明（`scripts/lpcc_eval.py`，bxsj 的留言板，求值对象继承 NPC 并重写 `edit()` 记录调用，`command("post 标题")`）：HEAD 拒绝「你好」和「你好吗」、放行 23 个字的标题；改后接受前两个、拒绝第三个；shenmo 的 `named.lpc invalid_new_name("张三")`：HEAD 回 `名字只能是2-4个中文字。`，改后回 0。抽样 24 + 15 个库的 HEAD / 工作树加载对比 0 退步。

## 按字节写的汉字循环、茶馆猜诗和同盟频道标题（2026-10-23，KB 06 §7.363）

老档按字节做「一个汉字」：`while (i--) if (i % 2 == 0 && !is_chinese(name[i..<0]))` 只检查偶数下标，奇数位上的拉丁字母（`张a`）会过；茶馆猜诗 `mixup()` 用 `strlen(str)/2` 再 `j=j+j`、`str[k..k+1]` 交换两字节；泥潭系 `channeld` 的 `switch (strlen(fname)) case 4/6/8/10` 和 `strlen(family)==4/6` 按字节长度给同盟 / 门派名加空格。本驱动的 `strlen()` 和区间都按字符算。`scripts/lpc_fix_byte_char.py`：去掉奇偶项、把区间改成 `name[i..i]`，按字符重写 `mixup()` 并把 `strlen(first)>=14` 折成 7，频道标题的 case / 门派长度改成字符数（对照 aoxiangtianji）。本库 `channeld` 同盟 / 门派标题 1 个文件。证明（`scripts/lpcc_eval.py`）：sjplii 的 `check_legal_name` 在 HEAD 接受「张a」、改后拒绝，两边都接受「张三」；xkx100 的 `clubpoem->mixup("离离原上草")` 得到「离离原草上」（真交换汉字）；nitan_san 两字同盟名得到 `【 兄  弟 】`。关键对象加载通过。

## 血条 / 表情标题按字节算显示宽度（2026-10-23，KB 06 §7.365）

老档把汉字当两字节：`bar_string[0..(val * N / max) * 2 - 1]` 把「格数」换成字节下标，半格血条在本驱动（按字符算区间）上会整条画满；巫师表情 `edemote` 的 `repeat_string("─", 13 - (strlen(emotion) / 2))` 也会少减汉字宽度。`scripts/lpc_fix_display_pad.py`：去掉 CJK 血条 / 空白条上的 `* 2`（`jings`/`qis` 赋值和 `blank_string3[0..(23-a)]` 的 23→11 一并改），表情标题去掉 `/ 2`；ASCII 空格的 `none_string` / `empty_string` 仍保留 `* 2`（一格两个空格）。本库 2 处（1 个文件）。证明（`lpcc_eval.py` hhsj）：`tribar_graph(6,9,12)` 在 HEAD 画出整条 12 个■，改后为 6 个■+3 个□；麻将 `strlen(tempB)/2` 是两字符牌码，未改。


## 中文名 / 验证码仍按 GBK 取「两字节一字」（2026-10-23，KB 06 §7.373）

`pname = pname[(random(sizeof(pname)) & 0xFFFE)..<1]; pname = pname[0..1];` 在按字符计下标时会取出两个汉字。`scripts/lpc_fix_pname_slice.py` 去掉掩码并把收尾改成 `[0..0]`（`pname`/`pname2`/`sec_name`/`str`/`str1`）。本库 4 处。证明：nt1 生成名长度 2–4；HEAD 常见 3–5。



## yuanwai 孤儿 call_out announce_success（2026-10-27，KB 06 §7.349 Also）

`d/changan/npc/yuanwai.lpc`（及 aoxiangtianji 的 `d/city` 副本）在 `check_daughter` 里 `call_out("announce_success", …)`，但本文件从未定义该函数；同系也无实现。到点会 *Undefined function*。`cry_daughter` 已完成认亲与赠书，删除这对 `remove_call_out`/`call_out`。证明：扫描 HIT call_out→announce_success 且无定义；改后残渣 0。

## 深度功能测试（2026-10-27，§6.25 zhongling tell_object 引号错位）

`d/wanjiegu/npc/zhongling`（及同路径副本）的 `tell_object("who, 钟灵脱下一双绣花鞋。\n")` 把对象参数写进了字符串；改为 `tell_object(who, "…")`。证明：原文错位；改后加载，语料残渣 0。

## 深度功能测试（2026-10-27，§6.10 未知 pragma save_binary/optimize）

删除本库中 FluffOS 不认的 `#pragma save_binary` / `#pragma optimize…` 行。


## securityd 的存档 read 表丢了：`Domain` 身份读 `/d/` 下的文件回 0，1 处（2026-11-02，KB 06 §7.374）

老驱动时代管理员把 `securityd.lpc` 的 read 规则存进了 `data/static/securityd.o`，档案里没有这个存档：凡不是 wizard / room / NPC / item 的对象（euid 是 `Domain`，来自 `/d`、`/obj`、`/clone` 的 `creator_file()`）现在什么都读不到——`read_file()` 直接回 0（读被拒绝不报错，只是回 0）。红楼梦 / 西游记的书章（`d/obj/books-nonskill/hmeng*.lpc` 的 `start_more(read_file(..))`）空白，诗社连加载都过不去，迷宫房间拿不到地图。本库 1 处（1 个文件）：`adm/daemons/securityd.lpc`。`scripts/lpc_fix_read_trust.py` 在 `valid_read()` 的 `if (!euid) return 0;` 之前加一条带标记的规则：`Domain` 对象可以读 `/d/` 下的文件，每个对象可以读自己旁边的文件（`__DIR__ "maze.map"`）；`/data`、`/adm`、`/log`、`/u` 照旧。证明：求值对象放在 `/d/` 下的目录（euid `Domain`），改前 `read_file` 回 0，改后回文件首行；HEAD / 工作树加载对比 0 退步。

## 深度功能测试（2026-11-03，§7.19 enable_player 重入）

`feature/command.lpc` 的 `enable_player()` 加 `in_enable_player_now` 守卫（`scripts/lpc_fix_enable_player_guard.py`，KB 05 7.19）：门派 NPC `init()`→`setup()`→`enable_player()`→`enable_commands()` 再跑 `init()` 时直接返回，避免 Too deep recursion。

## 深度功能测试（§10.7，2026-11-10，扬州客店）

pristine + build-debug，port 40110。

- **流程**：纯字母 ID（数字 ID 会被拒）→ 双密码 → 类型 5 → `m` → 世外桃源；`register`/`decide` → `west`/`out` → `wash` → `born 扬州人氏`（规则 pager）→ 客店；`look`/`score`；`quit`「欢迎下次再来！」。约 15s 旁听无 `*Error`/`执行时段错误`。
- 本轮无新编程缺陷。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug，归档端口 40110。`scripts/play_login.py` 注册/连线并验证入世界，驱动 stdout 与新增 `debug.log` 均 0 错误/警告。本轮无新编程缺陷。

## `sefun::cat()` 缺文件与目录保护修复（2026-11-15，KB 06 §7.388）

- `adm/simul_efun/file.lpc` 中的 `cat()` 未对其 `read_file()` 返回值判空（存在前置 `seteuid()`、`file_size()` 上限、`SECURITY_D->valid_read()` 或局部变量赋值，因而绕过了早期的裸体正则），缺失文件、目录或不可读时返回 `0` 并送入 `write()` / `receive()`；已通过 `scripts/lpc_fix_cat_unchecked.py --apply` 补全 `|| ""` 保护。
- 验证：`lpcc_eval.py` 缺失文件/目录 `cat()` 探针加载通过（`ZZT e1=0 e2=0`，无非字符串送入 `receive_message()`），`scripts/lpc_fix_cat_unchecked.py` 幂等复扫剩余 0。

## `family` 映射未判空索引修复（2026-11-19，KB 05 §7.30）

- 通过 `scripts/lpc_fix_family_guard.py --apply` 为 `10` 个 `.h`（`/d/mingjiao/npc/tangzhu.h`、`/kungfu/class/shaolin/cheng.h`、`/kungfu/class/shaolin/dao.h`、`/kungfu/class/shaolin/hui.h`、`/kungfu/class/shaolin/qing.h`、`/version/d/mingjiao/npc/tangzhu.h`、`/version/kungfu/class/shaolin/cheng.h`、`/version/kungfu/class/shaolin/dao.h`、`/version/kungfu/class/shaolin/hui.h`、`/version/kungfu/class/shaolin/qing.h`） 中未判空直接索引 `["family_name"]`/`["generation"]` 的 `query("family")` 局部变量补充 `if (!mapp(...)) ... = ([ ]);` 防护，避免无门派玩家触发 `*Value being indexed is zero.`。
- 验证：全语料相关含头文件 `.lpc` 宿主与修改后 `.lpc` 共 `1,247` 目标经 `lpcc` 差分编译全部通过（`regressions=0`）；代表实测 `hy2002` `kunlun-zhang->valid_learn`、`bixiecanyang` `cheng.h`、`bxsj` `pfm_control.h` 均由 `--head` `*Value being indexed is zero.` 转为 `err=0`；`lpc_format_changed.py` 与 `scripts/lint.py --files` 零错误零告警。
## `->query*()` 拼写错误修复（2026-11-19，KB 06 §7.397）

- 全语料排查无定义函数调用（`call_other` 静默返回 `0`），修正 `/d/emei/obj/tianxiang-gao.lpc`、`/adm/daemons/test.lpc`、`/adm/daemons/combatd.lpc`（共 `3` 个文件） 中的 `->qurey`/`->qeury`/`->quert`/`->queyr`/`->quety_temp`/`->querk_skill`/`->quert_respect`/`->query_tmp`/`->quary`/`->queryr`/`->quer` 等拼写错误为标准方法名，消除功能失效或条件误放行问题（保留原文件行尾）。
- 验证：全批 `698` 文件（`691/698` 编译通过、`7` 处为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表对比验证通过（`dtxywzxzb` 非蜀山 `valid_learn` 由 `1` 转为 `0`，`fqyy2` `qurey=0 -> query=50`）；`scripts/lint.py`（新增 `query-method-typo`，共 `69` 条规则）全库与 `--fast` 零错误零告警；`10` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。
## `->receive_*`/`->set_temp`/`->delete_temp` 等调用拼写错误修复（2026-11-19，KB 06 §7.398）

- 续查全语料无定义 `call_other` 调用（静默返回 `0`），修正 `/kungfu/skill/lingshe-zhangfa.lpc`（共 `1` 个文件） 中的 `->recieve_damage`/`->recieve_wound`/`->recieve_curing`/`->delte_temp`/`->delet_temp`/`->settemp`/`->se_temp`/`->stat_busy`/`->query_skil`/`->quert_skill`/`->queyr_skill` 拼写错误为标准方法名（并顺手将 `lingshe-zhangfa.lpc` 中的 `"linshe-zhangfa"` 修正为 `"lingshe-zhangfa"`）（保留原文件行尾）。
- 验证：全批 `359` 文件中 `321` 个 `.lpc` 差分编译通过 `313/321`（`8` 处为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表实测通过（`bxsj` `recieve_damage=100 -> receive_damage=60`，`tybxjh` `delet_temp=1 -> delete_temp=0`）；`scripts/lint.py`（新增 `call-method-typo`，共 `70` 条规则）全库与 `--fast` 零错误零告警；`8` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。

## ES2 `F_DBASE` 单参 `set("`/`set_temp("` 与悬空逗号修复（2026-11-20，KB 06 §7.414）

- 修复 `/kungfu/condition/xixing-fanshi.lpc`、`/kungfu/condition/xuanming_poison.lpc` 中仅传单一属性名的 `set("k")`/`set_temp("k")`（ES2/Nitan7 `F_DBASE` 缺省第 2 参数为 `0` 致标记失效或写错键名）及 `set("k",)` 悬空逗号编译错误：按各自语义分别补 `", 1"` / `", 0"`、修正 `delete_temp("playing")`（`flute.h` `delete/playing` 笔误）、`delete_temp("apply/long")`（`silk3a.lpc`）、`set_temp("die_reason", ...)`（状态死亡原因）或还原被脚本倒置的双参 `set(prop, var)` / 拼写错误。
- 验证：全批 `1348` 文件 / `182` 馆完成，代表实测涵盖 `21` 馆差分 `lpcc --batch`（零新增编译退化）、`lpcc_eval.py` 前后对照（`fengyun434` / `dtxyzjb` / `bxsj silk3a` / `hell xixing-fanshi` / `jym lu` / `wdxtym dymo+baihu` / `xbtxiii damo` / `xkm tu` / `xajhxo cloth` / `esI copperman` / `xixingzhanji logind` 均通过）、`lpc_format_changed.py --apply` 零重排、`scripts/lint.py`（新增 `one-arg-set` 规则，共 `85` 条）全库 `--all` 与 `--fast` 零错误零告警，以及 `10` 馆代表实机 `play_boot.sh`+`play_stop.sh` 启动正常且 `ZERO_DRIVERS`。

## 2026-11-23 `qujing-gunfa.lpc` 空手解引用 `query_temp("weapon")->query("name")` 崩溃修复（KB 04 §6.56）

- 修复 `/kungfu/skill/qujing-gunfa.lpc:125,128` `query_action(object me, object weapon)` 中未判空直接内联解引用 `me->query_temp("weapon")->query("name")` 致空手触发 `*Bad argument 1 to EFUN call_other() Got: int(0)` 崩溃的缺陷：优先取形参 `weapon` 并补 `objectp()` 判空守卫（无兵器兜底 `"长棍"`，保留原 LF 行尾）。
- 验证：`lpc_format_changed.py` `0` 错误；`lpcc_eval.py`（`hell` 及 `6` 馆代表）`query_action(me, 0)` 返回有效招式映射 `PASS`；`scripts/lint.py`（规则 #117 `qujing-gunfa-weapon-name`，共 117 条）`--changed HEAD` 与 `--fast` 零错误零告警。
- 2026-11-25（KB 04 §6.95）：修复 `/cmds/usr/checkskill.lpc` `mixed *value;` 声明在 `replace_string()` 触发类型错误阻断编译（改为 `mixed value;`）；`lpcc --batch` 零告警通过，扩展回归规则 `nitan-checkskill-mixed-array`。

## 2026-11-28 牌桌 `clone/game/pai.lpc` `do_press()` 裸 `press` 崩溃修复（KB 06 §7.430）

- 修复 `clone/game/pai.lpc` 的 `do_press()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%s %d", id, n)`，导致牌局中输入裸 `press` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (!arg || sscanf(arg, "%s %d", id, n) != 2)`（`game-pai-do-press-null-arg`）。

## 深度功能测试（2026-11-30 Readiness Pass Wave 23）

- 全套四项巡检全部通过：`play_survey --relogin` 登录/存盘/重登 `in/0err/relogin:in:0`，实机漫游 `0` 报错，可达房间加载 `250/250`、对象 `132/132`、`0` 死出口，全指令加载 `91/91`，裸指令 `0` 报错。

## 深度功能测试（2026-12-01，Readiness Pass 2 Wave 23 实机全指令与战斗巡检）

- 使用 `scripts/play_sweep_many.py --probe sweep --shapes quick` 与 `--probe combat` 巡检：全指令（`175v/0err`）与实机战斗（`3t/0err`）均 0 运行时错误。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 11 跨馆 `clone.lpc` 总清扫）

- 同步修复 `cmds/wiz/clone.lpc` 在 `destruct(obj)` 后返回 `notify_fail(...)`（`= 0`）触发 `Illegal to move or destruct an object ... defining actions` 的问题（改为 `write(...); return 1;`，KB 06 §7.475 / Rule #257 `clone-destruct-notify-fail`）。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 13 跨馆 `clone`/`call` 总清扫）

- 同步修复 `cmds/*/clone.lpc` 在 `file->name(1)` 返回 `0` 时调用 `filter_color()` 报错的问题（KB 06 §7.476 / Rule #258 `clone-filter-color-null-name`）。

## 深度功能测试（2026-12-03，Pass 3 Wave 16 巫师命令复测）

- Pass 3 巫师命令实测：263 个巫师/管理命令实测无任何运行期/编译期报错（0 runtime/compile）。

## Readiness C2 Wave 22 深度复测（2026-12-20）

- `play_survey.py --relogin`：`in`（`10` 步，`0` 错误，`in:0`）。
- `play_walk_probe.py`：`1` 房间 / `4` 步 / `0` findings；`play_combat_probe.py`：`0` findings。
- `play_sweep_lib.py --shapes one`：在 `360s` 超时前推进至第 `146` 动词（`team`），`0` 运行期错误。
- `lpc_reach_census.py`：`250` 房间 / `132` 对象 / `0` 死出口（起点 `/d/city/kedian`）。
- `lpc_warnings.py`：`7274` 编译通过 / `13` 失败，`0` 条警告。
- 结论：clean，无源码改动。
