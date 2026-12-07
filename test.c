#include <assert.h>
#include "main/reader.h"
#include "main/pages.h"
int main(void) {
    int count = sizeof pages / sizeof pages[0];
    Reader r = {0};
    for (int i=0; i<count+2; i++) press(&r,2,count);
    assert(r.page == count-1);
    press(&r,1,count);
    assert(r.dark && r.page == count-1);
    for (int i=0; i<count+2; i++) press(&r,0,count);
    assert(r.page == 0);
    press(&r,2,1);
    assert(r.page == 0);
}
