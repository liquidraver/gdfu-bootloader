#ifndef PROXY_EXIT_LOGIC_H
#define PROXY_EXIT_LOGIC_H

// When the Companion Bootloader hands the board back to its firmware. Host-testable; main.c's
// proxy loop feeds it and does the reset. It only decides; the caller also requires a valid app.
//
// - Idle: no app connected and nothing in flight for PROXY_EXIT_IDLE_MS (PROXY_EXIT_AFTER_UPDATE_MS
//   once an update has completed in this run).
// - Button: the DFU button held for PROXY_EXIT_BUTTON_MS while nothing is in flight. The press that
//   started the proxy does not count: the button must be seen released first.
#include <stdbool.h>
#include <stdint.h>

#define PROXY_EXIT_IDLE_MS (10u * 60u * 1000u)
#define PROXY_EXIT_AFTER_UPDATE_MS (60u * 1000u)
#define PROXY_EXIT_BUTTON_MS 100u

typedef struct
{
  uint32_t idle_since_ms;
  uint32_t button_down_since_ms;
  bool button_armed; // released at least once since entry
  bool button_down;
} proxy_exit_t;

static inline void proxy_exit_init(proxy_exit_t *e, uint32_t now_ms)
{
  e->idle_since_ms = now_ms;
  e->button_down_since_ms = now_ms;
  e->button_armed = false;
  e->button_down = true; // treat as held until a release is seen
}

// busy: a session, frame or command is in flight. updated: an update completed in this run.
static inline bool proxy_exit_due(proxy_exit_t *e, uint32_t now_ms, bool connected, bool busy, bool updated,
                                  bool button_down)
{
  if (!button_down)
  {
    e->button_armed = true;
  }
  else if (!e->button_down)
  {
    e->button_down_since_ms = now_ms;
  }
  e->button_down = button_down;

  if (busy)
  {
    e->idle_since_ms = now_ms;
    return false;
  }
  if (e->button_armed && button_down && (uint32_t)(now_ms - e->button_down_since_ms) >= PROXY_EXIT_BUTTON_MS)
  {
    return true;
  }
  if (connected)
  {
    e->idle_since_ms = now_ms;
    return false;
  }
  uint32_t const limit = updated ? PROXY_EXIT_AFTER_UPDATE_MS : PROXY_EXIT_IDLE_MS;
  return (uint32_t)(now_ms - e->idle_since_ms) >= limit;
}

#endif
