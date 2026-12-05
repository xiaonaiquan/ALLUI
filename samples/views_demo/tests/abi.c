#include <stddef.h>

#include "radium_views.h"

_Static_assert(sizeof(radium_control_options_v1) == 64, "options layout");
_Static_assert(offsetof(radium_control_options_v1, accessible_name) == 48,
               "name offset");
_Static_assert(sizeof(radium_layout_v1) == 16, "layout options");
_Static_assert(sizeof(radium_control_state_v1) == 24, "state layout");
_Static_assert(sizeof(radium_control_event_v1) == 40, "event layout");
_Static_assert(sizeof(radium_views_api_v1) == 160, "Views function table");
_Static_assert(sizeof(radium_embed_api_v1) == 104,
               "existing embed ABI unchanged");
int main(void) {
  return 0;
}
