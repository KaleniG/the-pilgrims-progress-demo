/* Keeps the screen black until the game shows its picture.
 *
 *   cover CLASS BARS WIDTH HEIGHT [alone]
 *
 * CLASS can be several, with | between them. "alone" is for an X server without a desktop.
 *
 * While the game starts, you would see a small window, white areas and then the picture, which
 * looks like flickering. This puts a black window above all of that until the game's window (the
 * one with that class) has been as large as the screen for a moment, without a white area. In
 * the meantime, the program BARS (see bars.c) paints what is beside the picture; "-" for none.
 *
 * It also keeps the game's window where you see it, see place(). */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xrandr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/wait.h>
#include <unistd.h>

#define STEP 50     /* milliseconds */
#define READY 800   /* how long the game's window has to be there */
#define WHITE 6000  /* longest wait for white areas to go; the game could really be white */
#define LONGEST 20000 /* the game could show a message instead */
#define AFTER 15000 /* how long to look after the window's place afterwards */

static int ignore(Display *display, XErrorEvent *error) { (void)display; (void)error; return 0; }

/* Whether a class is one of those in "one|two" */
static int fits(const char *class, const char *wanted) {
  size_t length = strlen(class);
  for (const char *at = wanted; at; at = strchr(at, '|')) {
    if (*at == '|') at++;
    if (!strncasecmp(at, class, length) && (!at[length] || at[length] == '|')) return 1;
  }
  return 0;
}

static Window find(Display *display, Window in, const char *class, int width, int height, int depth) {
  Window root, parent, *children = NULL, found = 0;
  unsigned count = 0;
  if (!XQueryTree(display, in, &root, &parent, &children, &count)) return 0;
  for (unsigned i = 0; i < count && !found; i++) {
    XClassHint hint = {0};
    XWindowAttributes a;
    if (XGetClassHint(display, children[i], &hint)) {
      if (hint.res_class && fits(hint.res_class, class) && XGetWindowAttributes(display, children[i], &a) &&
          a.map_state == IsViewable && a.width >= width && a.height >= height) found = children[i];
      if (hint.res_name) XFree(hint.res_name);
      if (hint.res_class) XFree(hint.res_class);
    }
    if (!found && depth) found = find(display, children[i], class, width, height, depth - 1);
  }
  if (children) XFree(children);
  return found;
}

/* Whether there is a white area in the window, wider than any letter: a few lines of it tell */
static int white(Display *display, Window window, int width, int height) {
  int found = 0;
  for (int line = 0; line < 24; line++) {
    XImage *image = XGetImage(display, window, 0, (2 * line + 1) * height / 48, width, 1, AllPlanes, ZPixmap);
    if (!image) continue;
    for (int x = 0, run = 0; x < width; x += 4) {
      run = (XGetPixel(image, x, 0) & 0xffffff) == 0xffffff ? run + 4 : 0;
      if (run > width / 10) { found++; break; }
    }
    XDestroyImage(image);
  }
  return found >= 2;
}

static void paint(char *bars, Window window, char *width, char *height) {
  char number[32];
  snprintf(number, sizeof number, "%lu", window);
  if (!strcmp(bars, "-")) return;
  pid_t pid = fork();
  if (pid == 0) { execl(bars, bars, number, width, height, (char *)NULL); _exit(1); }
  if (pid > 0) waitpid(pid, NULL, 0);
}

/* In an X server without a desktop, new windows would open above the black one for a moment. There,
 * this is what puts them on the screen, below it. On the desktop, only the desktop may do that:
 * if this was faster than GNOME, right after the X server started, GNOME would crash. */
static void below(Display *display, Window black) {
  while (XPending(display)) {
    XEvent event;
    XNextEvent(display, &event);
    if (event.type == MapRequest) {
      XWindowChanges change = {.sibling = black, .stack_mode = Below};
      XConfigureWindow(display, event.xmaprequest.window, CWSibling | CWStackMode, &change);
      XMapWindow(display, event.xmaprequest.window);
    } else if (event.type == ConfigureRequest) {
      XConfigureRequestEvent *wish = &event.xconfigurerequest;
      XWindowChanges change = {.x = wish->x, .y = wish->y, .width = wish->width, .height = wish->height, .border_width = wish->border_width};
      XConfigureWindow(display, wish->window, wish->value_mask & (CWX | CWY | CWWidth | CWHeight | CWBorderWidth), &change);
    }
  }
  XFlush(display);
}

/* When the game turns its small window into one as large as the screen, GNOME sometimes shows it at
 * the right place, but the X server keeps it where the small one was. Then all clicks land beside
 * where the mouse is. GNOME sees nothing to correct, so this moves the window without asking it:
 * nobody is asked about windows that are marked with override_redirect. */
static void place(Display *display, Window game, const XRRMonitorInfo *monitors, int count, int x, int y) {
  XSetWindowAttributes mark = {.override_redirect = True};
  Window child;
  int at_x, at_y;
  if (!XTranslateCoordinates(display, game, DefaultRootWindow(display), 0, 0, &at_x, &at_y, &child)) return;
  if (at_x == x && at_y == y) return;
  for (int i = 0; i < count; i++) if (at_x == monitors[i].x && at_y == monitors[i].y) return;
  XChangeWindowAttributes(display, game, CWOverrideRedirect, &mark);
  XMoveWindow(display, game, x, y);
  mark.override_redirect = False;
  XChangeWindowAttributes(display, game, CWOverrideRedirect, &mark);
  XSync(display, False);
}

int main(int argc, char **argv) {
  if (argc != 5 && argc != 6) return 2;
  int alone = argc == 6 && !strcmp(argv[5], "alone");
  Display *display = XOpenDisplay(NULL);
  if (!display) return 1;
  XSetErrorHandler(ignore);
  int screen = DefaultScreen(display), x = 0, y = 0, count = 0;
  int width = DisplayWidth(display, screen), height = DisplayHeight(display, screen);
  /* With several monitors, only the main one, where the game opens */
  XRRMonitorInfo *monitors = XRRGetMonitors(display, DefaultRootWindow(display), True, &count);
  for (int i = 0; i < count; i++) if (monitors[i].primary) {
    x = monitors[i].x; y = monitors[i].y; width = monitors[i].width; height = monitors[i].height;
  }
  XSetWindowAttributes values = {.background_pixel = BlackPixel(display, screen), .override_redirect = True};
  Window black = XCreateWindow(display, DefaultRootWindow(display), x, y, width, height, 0, CopyFromParent,
                               InputOutput, CopyFromParent, CWBackPixel | CWOverrideRedirect, &values);
  XMapRaised(display, black);
  if (alone) XSelectInput(display, DefaultRootWindow(display), SubstructureRedirectMask);
  XSync(display, False);
  for (int time = 0, ready = 0, waited = 0; time < LONGEST && ready < READY; time += STEP) {
    for (int i = 0; i < STEP / 5; i++) { usleep(5000); if (alone) below(display, black); }
    XRaiseWindow(display, black);
    Window game = find(display, DefaultRootWindow(display), argv[1], width, height, 2);
    ready = game ? ready + STEP : 0;
    if (!game || ready % 200) continue;
    if (alone) { /* the script may still move it to the middle */
      static int last_x, last_y;
      int at_x = 0, at_y = 0;
      Window child;
      XTranslateCoordinates(display, game, DefaultRootWindow(display), 0, 0, &at_x, &at_y, &child);
      if (at_x != last_x || at_y != last_y) ready = 0;
      last_x = at_x; last_y = at_y;
    } else {
      place(display, game, monitors, count, x, y);
    }
    paint(argv[2], game, argv[3], argv[4]);
    if (waited < WHITE && white(display, game, width, height)) { ready = 0; waited += 200; }
  }
  if (alone) XSelectInput(display, DefaultRootWindow(display), 0);
  XDestroyWindow(display, black);
  XSync(display, False);
  for (int time = 0; time < AFTER && !alone; time += 250) {
    Window game = find(display, DefaultRootWindow(display), argv[1], width, height, 2);
    if (game) place(display, game, monitors, count, x, y);
    usleep(250000);
  }
  XCloseDisplay(display);
  return 0;
}
