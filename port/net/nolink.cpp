// The connection of a program built without one (port/net/link.h): there's never a
// session, and it says so.
#include "link.h"
#include <string.h>

static int none() { return 0; }

extern "C" {
int link_host(const char *, const char *, char *, int) { return none(); }
int link_join(const char *, const char *) { return none(); }
int link_own_player(void) { return none(); }
int link_host_player(void) { return none(); }
int link_send(int, const void *, int, int) { return none(); }
int link_cancel(int) { return none(); }
int link_waiting(void) { return none(); }
int link_next(LinkEvent *event, void *, int)
{
    memset(event, 0, sizeof *event);
    return none();
}
int link_set_data(const void *, int) { return none(); }
int link_player_data(int, void *, int) { return none(); }
int link_put_out(int) { return none(); }
int link_chat(int, const char *) { return none(); }
int link_describe(const void *, int) { return none(); }
int link_description(void *, int) { return none(); }
void link_close(void) {}
const char *link_error(void) { return "This program was built without playing over a network."; }
}
