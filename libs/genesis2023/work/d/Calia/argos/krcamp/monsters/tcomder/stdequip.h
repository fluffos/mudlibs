void equip_me() {
    object this=this_object();
    object pouch;
    int i;
    clone_object(WEAPON_DIR+"tcsword")->move(this);
    clone_object(ARMOUR_DIR+"smail")->move(this);
    clone_object(ARMOUR_DIR+"shelmet")->move(this);
    clone_object(ARMOUR_DIR+"sshield")->move(this);
    clone_object(ARMOUR_DIR+"stunic")->move(this);
    clone_object(ARMOUR_DIR+"tccloak")->move(this);
    clone_object(ARMOUR_DIR+"sboots")->move(this);
    command("wield all");
    command("wear all");
    if ((random(2))==0) /* dagger or pouch for loot */
       clone_object(WEAPON_DIR+"sdagger")->move(this);
    else {
       pouch=clone_object(OBJ_DIR+"pouch");
       pouch->move(this);
       MONEY_MAKE_TO(random(12), "gold", pouch, 0);
       for (i=0; i<random(4); i++) (clone_object(OBJ_DIR+"jerky"))->move(pouch);
       pouch->add_prop(CONT_I_CLOSED,1);
    }
}
