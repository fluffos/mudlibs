/*
 * Room mob spawning helper for /d/Cirath/ (reconstructed from call sites).
 */

#ifndef CIRATH_COMMON_MOBBER_H
#define CIRATH_COMMON_MOBBER_H

varargs void
bring_room_mob(string id, string path, int max_num, int flag)
{
    int i, cur;
    object ob;

    cur = sizeof(filter(all_inventory(this_object()),
        (: objectp($1) && living($1) && $1->id($(id)) :)));
    for (i = cur; i < max_num; i++)
    {
        ob = clone_object(path);
        if (ob)
            ob->move(this_object(), 1);
    }
}

#endif
