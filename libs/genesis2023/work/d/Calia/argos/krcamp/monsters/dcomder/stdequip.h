void equip_me() {
    object this=this_object();
    object pouch=clone_object(OBJ_DIR+"pouch");
    int i;
    clone_object(WEAPON_DIR+"dcsword")->move(this);
    clone_object(ARMOUR_DIR+"somail")->move(this);
    clone_object(ARMOUR_DIR+"sohelmet")->move(this);
    clone_object(ARMOUR_DIR+"soshield")->move(this);
    clone_object(ARMOUR_DIR+"stunic")->move(this);
    clone_object(ARMOUR_DIR+"dccloak")->move(this);
    clone_object(ARMOUR_DIR+"sboots")->move(this);
    command("wield all");
    command("wear all");
    clone_object(WEAPON_DIR+"stilleto")->move(this);
    pouch->move(this);
    MONEY_MAKE_TO(random(10), "gold", pouch, 0);
    for (i=0; i<random(4); i++) (clone_object(OBJ_DIR+"jerky"))->move(pouch);
    pouch->add_prop(CONT_I_CLOSED,1);
}
