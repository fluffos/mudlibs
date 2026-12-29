// npc.c

#include <command.h>

inherit CHARACTER;
inherit F_CLEAN_UP;

object carry_object(string file)
{
	object ob;

	if( !objectp(ob = new(file)) ) return 0;
	ob->move(this_object());
	return ob;
}

object add_money(string type, int amount)
{
	object ob;

	if (!clonep()) return 0;
	ob = carry_object("/clone/money/" + type);
	if( !ob ) return 0;
	ob->set_amount(amount);
}

int accept_fight(object who)
{
	string att;

	att = query("attitude");

	if( is_fighting() )	switch(att) {
		case "heroism":
			command("say 哼！出招吧！\n");
			break;
		default:
			command("say 想倚多为胜，这不是欺人太甚吗！\n");
			return 0;
	}

	if( (int)query("jing") * 100 / ((int)query("max_jing") > 0 ? (int)query("max_jing") : 1) >= 90
	&&	(int)query("qi") * 100 / ((int)query("max_qi") > 0 ? (int)query("max_qi") : 1) >= 90 ) {
		switch(att) {
			case "friendly":
				command("say " + RANK_D->query_self(this_object())
					+ "怎么可能是" + RANK_D->query_respect(who)
					+ "的对手？\n");
				return 0;
			case "aggressive":
			case "killer":
				command("say 哼！出招吧！\n");
				break;
			default:
				if( !is_fighting() )
					command("say 既然" + RANK_D->query_respect(who)
						+ "赐教，" + RANK_D->query_self(this_object())
						+ "只好奉陪。\n");
		}
		return 1;
	} else
		return 0;
}

// This function is called by the reset() of the room that creates this
// npc. When this function is called, it means the room demand the npc
// to return its startroom.
int return_home(object home)
{
	// Are we at home already?
	if( !environment()
	||	environment()==home )
		return 1;

	// Are we able to leave?
	if( !living(this_object())
	||	is_fighting()
	||	!mapp(environment()->query("exits")) ) return 0;

	// Leave for home now.
	message("vision", this_object()->name() + "急急忙忙地离开了。\n",
		environment(), this_object());
	return move(home);
}

// This is the chat function dispatcher. If you use function type chat
// message, you can either define your own functions or use the default
// ones.
int chat()
{
	string *msg,*emotes;
	int chance, rnd;
        object *inv;
        string action,target;

	if( !environment() ) return 0;

        if( query_temp("is_unconcious") ) return 0;

        if (query("neili")>100 && query("max_neili") > 200 
            && query("race") == "人类" && !is_busy()) {
                if (query("eff_jing")
                && query("jing")*100/query("eff_jing") <= 80)
                        command("exert regenerate");

                if (query("eff_qi") && query("qi") >= 0
                && query("qi")*100/query("eff_qi") <= 80)
                        command("exert recover");
                              
                if (query("eff_qi") && query("qi") >= 0
                && query("max_qi") && !is_fighting() && !query("mute")
                && query_skill_mapped("force")
                && query_skill("force") > 50
                && query("eff_qi") < query("max_qi")
                && query("eff_qi") >= query("max_qi")/3)
                        command("exert heal");

                if (query("max_neili")
                && query("neili")*100/query("max_neili") <= 80
                && !is_fighting()
                && query_skill("force") > 50
                && query_skill_mapped("force")
                && query("combat_exp")>500000)
                command("dazuo 20");

        }
        if( !chance = (int)query(is_fighting()? "chat_chance_combat": "chat_chance") )
		return 0;

 /*       if(!random(250) && !is_fighting() && !is_ghost() ){

            emotes = EMOTE_D->query_all_emote();

            inv = all_inventory(environment());

            action = emotes[random(sizeof(emotes))];

            target = inv[random(sizeof(inv))]->query("id");

           (!random(3) )? command(action) : command(action +" "+target);

        }
        if( !query_temp("no_kill") ) 
        {
        if(!random(1500) && !is_fighting() && !is_ghost() ){

            inv = all_inventory(environment());

            target = inv[random(sizeof(inv))]->query("id");

            command("fight"+" "+target);

        }

        if(!random(3000) && !is_fighting() && !is_ghost() ){

            inv = all_inventory(environment());

            target = inv[random(sizeof(inv))]->query("id");

            if (  target->query("age")>17 ){
            if (!query("shen")>0 && target->query("shen")<1000 ){
            command("say 你这武林败类，人人得而诛之！");
            command("kill"+" "+target);
            }
            if (!query("shen")<0 && target->query("shen")>1000 ){
            command("say 我最看不顺眼，你们这些正派人物了！");
            command("kill"+" "+target);
            }
            }
            command("say 不要乱走!");
        }
        }
*/
  if( arrayp(msg = query(is_fighting()? "chat_msg_combat": "chat_msg"))) {
        if( query_temp("is_unconcious") ) return 0;
		if( sizeof(msg) && random(100) < chance ) {
			rnd = random(sizeof(msg));
			if( stringp(msg[rnd]) )
				say(msg[rnd]);
			else if( functionp(msg[rnd]) )
				return evaluate(msg[rnd]);
		}
		return 1;
	}
}

// Default chat function: Let the npc random move to another room.
int random_move()
{
        mapping exits;
        string *dirs;
        object me = this_object();

        if( !mapp(exits = environment()->query("exits")) 
        || me->is_busy()) return 0;
        
        dirs = keys(exits);
        if (sizeof(dirs) < 1) return 0;
        command("go " + dirs[random(sizeof(dirs))]);
}


// Default chat function: Let the npc cast his/her enabled spells
void cast_spell(string spell)
{
	string spell_skill;

	if( stringp(spell_skill = query_skill_mapped("spells")))
		SKILL_D(spell_skill)->cast_spell(this_object(), spell);
}

// Default chat function: Let the npc exert his/her enabled force
int exert_function(string func)
{
	string force_skill;

	if( stringp(force_skill = query_skill_mapped("force")))
		SKILL_D(force_skill)->exert_function(this_object(), func);
}

// Default chat function: Let the npc perform special action with 
// his/her enabled martial art
int perform_action(string action)
{
	object weapon;
	string martial_skill, act;

        if( query_temp("feng") ) return 0;
	if( sscanf(action, "%s.%s", martial_skill, act) != 2 )
		return 0;
	martial_skill = query_skill_mapped(martial_skill);
	if( stringp(martial_skill) )
		return SKILL_D(martial_skill)->perform_action(this_object(), act);		
}

// Following add for making love...hehe ! Dec.1997 Venus
/*int accept_ai(object who)
{
	int tage;

	tage = query("age");

	if (tage>17)
	{
		command("say 既蒙" + RANK_D->query_respect(who)
	+ "青眼，" + RANK_D->query_self(this_object())	+ "恭敬不如从命。\n");
		return 1;
	} else
		return 0;
}

