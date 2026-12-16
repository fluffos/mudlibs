/* Binary bit handler, written by Quetzl    
 * Thanks to Elessar for inspiring this
 * April 1994               
 */

#ifndef QUE_BIT_HANDL
#define QUE_BIT_HANDL
#include <macros.h>

public int
query_bin_bits(int group, int left, int right, object who)
{
    int i, tot;
    string domain;
    int size = right - left + 1;
    domain = explode(MASTER, "/")[2];
    for (i=0; i<size; i++)
        tot += ((who->test_bit(domain, group, left+i))<<i);
     return tot;
}

public int
set_bin_bits(int group, int left, int right, object who,
                int dec)
{
    int i, currbit = 1;
    int size = right - left + 1;
    reset_euid();
    if ((currbit<<size) < dec+1)
        return 0;
    for (i = left, currbit = 1; i<=right; i++,
        (currbit = (currbit<<1)))
        (currbit & dec) ? (who->set_bit(group, i)) :
            (who->clear_bit(group, i));
    return 1;
}

public int
increase_bits(int group, int left, int right, object who,
              int negative)
{
    int new_val = query_bin_bits(group, left, right, who);
    (negative) ? (new_val--) : (new_val++);
    return set_bin_bits(group, left, right, who, new_val);
}

#endif
