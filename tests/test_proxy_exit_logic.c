#include <assert.h>
#include <stdio.h>

#include "proxy_exit_logic.h"

int main(void)
{
  proxy_exit_t e;

  // Entered by holding the button: holding it longer never exits.
  proxy_exit_init(&e, 1000u);
  assert(!proxy_exit_due(&e, 1000u, false, false, false, true));
  assert(!proxy_exit_due(&e, 5000u, false, false, false, true));
  // Released, then a press shorter than the hold time does nothing; a held press exits.
  assert(!proxy_exit_due(&e, 5010u, false, false, false, false));
  assert(!proxy_exit_due(&e, 5020u, false, false, false, true));
  assert(!proxy_exit_due(&e, 5020u + PROXY_EXIT_BUTTON_MS - 1u, false, false, false, true));
  assert(proxy_exit_due(&e, 5020u + PROXY_EXIT_BUTTON_MS, false, false, false, true));

  // The button never interrupts work in flight, even when connected.
  proxy_exit_init(&e, 0u);
  assert(!proxy_exit_due(&e, 10u, true, false, false, false));
  assert(!proxy_exit_due(&e, 20u, true, true, false, true));
  assert(!proxy_exit_due(&e, 20u + 10u * PROXY_EXIT_BUTTON_MS, true, true, false, true));
  // Once idle, the still-held button exits (connected or not).
  assert(proxy_exit_due(&e, 30u + 10u * PROXY_EXIT_BUTTON_MS, true, false, false, true));

  // Idle timeout: counts only while disconnected and idle; connection and work restart it.
  proxy_exit_init(&e, 0u);
  assert(!proxy_exit_due(&e, 0u, false, false, false, false));
  assert(!proxy_exit_due(&e, PROXY_EXIT_IDLE_MS - 1u, false, false, false, false));
  assert(!proxy_exit_due(&e, PROXY_EXIT_IDLE_MS - 1u, true, false, false, false)); // connected: restart
  assert(!proxy_exit_due(&e, 2u * PROXY_EXIT_IDLE_MS - 2u, false, false, false, false));
  assert(proxy_exit_due(&e, 2u * PROXY_EXIT_IDLE_MS - 1u, false, false, false, false));

  // After a completed update the idle limit is the short one.
  proxy_exit_init(&e, 0u);
  assert(!proxy_exit_due(&e, 100u, false, true, false, false)); // still finishing
  assert(!proxy_exit_due(&e, 100u + PROXY_EXIT_AFTER_UPDATE_MS - 1u, false, false, true, false));
  assert(proxy_exit_due(&e, 100u + PROXY_EXIT_AFTER_UPDATE_MS, false, false, true, false));

  // millis() wrap-around.
  proxy_exit_init(&e, 0xFFFFFF00u);
  assert(!proxy_exit_due(&e, 0xFFFFFF00u, false, false, false, false));
  assert(proxy_exit_due(&e, 0xFFFFFF00u + PROXY_EXIT_IDLE_MS, false, false, false, false));

  puts("proxy_exit_logic ok");
  return 0;
}
