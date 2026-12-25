// An XDND target for `scripts/check-host`: one mapped window that accepts a dropped
// `text/uri-list` and prints every URI it read, so a drag can be proved to have left the app.
//
// argv: optional X and Y for the window's origin (default 900 600, inside xvfb-run's 1920x1080).
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <xcb/xcb.h>

#define MARGIN_MS 6000

static xcb_atom_t intern(xcb_connection_t *c, const char *name) {
    xcb_intern_atom_reply_t *r = xcb_intern_atom_reply(c, xcb_intern_atom(c, 0, (uint16_t)strlen(name), name), NULL);
    xcb_atom_t a = r ? r->atom : XCB_ATOM_NONE;
    free(r);
    return a;
}

static void send_msg(xcb_connection_t *c, xcb_window_t to, xcb_atom_t type,
                     uint32_t d0, uint32_t d1, uint32_t d2, uint32_t d3, uint32_t d4) {
    xcb_client_message_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.response_type = XCB_CLIENT_MESSAGE;
    ev.format = 32u;
    ev.window = to;
    ev.type = type;
    ev.data.data32[0] = d0;
    ev.data.data32[1] = d1;
    ev.data.data32[2] = d2;
    ev.data.data32[3] = d3;
    ev.data.data32[4] = d4;
    xcb_send_event(c, 0, to, XCB_EVENT_MASK_NO_EVENT, (const char *)&ev);
    xcb_flush(c);
}

// One `uri=` line per CRLF- or NUL-terminated entry, so the check greps an exact string.
static int print_uris(const uint8_t *data, size_t len) {
    size_t at = 0u;
    int n = 0;
    while (at < len) {
        size_t end = at;
        while (end < len && data[end] != '\n' && data[end] != '\0') end++;
        size_t line = end;
        if (line > at && data[line - 1u] == '\r') line--;
        if (line > at) {
            printf("uri=");
            for (size_t k = at; k < line; k++) putchar((int)data[k]);
            putchar('\n');
            n++;
        }
        at = end + 1u;
    }
    fflush(stdout);
    return n;
}

int main(int argc, char **argv) {
    int16_t wx = argc > 1 ? (int16_t)atoi(argv[1]) : (int16_t)900;
    int16_t wy = argc > 2 ? (int16_t)atoi(argv[2]) : (int16_t)600;
    xcb_connection_t *c = xcb_connect(NULL, NULL);
    if (!c || xcb_connection_has_error(c)) {
        fprintf(stderr, "target: no X display\n");
        return 2;
    }
    const xcb_setup_t *setup = xcb_get_setup(c);
    xcb_screen_iterator_t it = xcb_setup_roots_iterator(setup);
    if (!it.data) {
        fprintf(stderr, "target: no X screen\n");
        return 2;
    }
    xcb_screen_t *scr = it.data;
    xcb_window_t win = xcb_generate_id(c);
    xcb_create_window(c, XCB_COPY_FROM_PARENT, win, scr->root, wx, wy, 400u, 300u, 0,
                      XCB_WINDOW_CLASS_INPUT_OUTPUT, scr->root_visual, 0, NULL);
    xcb_map_window(c, win);

    xcb_atom_t enter = intern(c, "XdndEnter");
    xcb_atom_t position = intern(c, "XdndPosition");
    xcb_atom_t status = intern(c, "XdndStatus");
    xcb_atom_t drop = intern(c, "XdndDrop");
    xcb_atom_t finished = intern(c, "XdndFinished");
    xcb_atom_t aware = intern(c, "XdndAware");
    xcb_atom_t selection = intern(c, "XdndSelection");
    xcb_atom_t copy = intern(c, "XdndActionCopy");
    xcb_atom_t uri_list = intern(c, "text/uri-list");
    xcb_atom_t prop = intern(c, "_CHECK_XDND_URI");
    if (enter == XCB_ATOM_NONE || status == XCB_ATOM_NONE || drop == XCB_ATOM_NONE
        || aware == XCB_ATOM_NONE || selection == XCB_ATOM_NONE || uri_list == XCB_ATOM_NONE
        || prop == XCB_ATOM_NONE) {
        fprintf(stderr, "target: an atom was refused\n");
        return 2;
    }
    // The version lives in XdndAware's value, not its type. 5 is what the host advertises.
    uint32_t version = 5u;
    xcb_change_property(c, XCB_PROP_MODE_REPLACE, win, aware, XCB_ATOM_ATOM, 32u, 1u, &version);
    xcb_flush(c);
    printf("ready win=%u x=%d y=%d\n", (unsigned)win, (int)wx, (int)wy);
    fflush(stdout);

    xcb_window_t source = XCB_WINDOW_NONE;
    xcb_atom_t notify_target = XCB_ATOM_NONE;
    bool accepted = false;
    bool finished_sent = false;
    for (unsigned tick = 0u; tick < MARGIN_MS / 100u; tick++) {
        struct pollfd pfd = { .fd = xcb_get_file_descriptor(c), .events = POLLIN, .revents = 0 };
        int pr = poll(&pfd, 1u, 100);
        if (pr < 0) {
            fprintf(stderr, "target: poll failed\n");
            return 2;
        }
        xcb_generic_event_t *ev;
        while ((ev = xcb_poll_for_event(c)) != NULL) {
            uint8_t type = ev->response_type & 0x7Fu;
            if (type == XCB_CLIENT_MESSAGE) {
                const xcb_client_message_event_t *cm = (const xcb_client_message_event_t *)ev;
                if (cm->type == enter && source == XCB_WINDOW_NONE) {
                    source = cm->data.data32[0];
                    send_msg(c, source, status, win, 1u, 0u, 0u, copy);
                } else if (cm->type == position && source != XCB_WINDOW_NONE) {
                    // The rectangle is empty and the action is Copy: this window takes the drop.
                    send_msg(c, source, status, win, 1u, 0u, 0u, copy);
                } else if (cm->type == drop && source != XCB_WINDOW_NONE && notify_target == XCB_ATOM_NONE) {
                    notify_target = uri_list;
                    uint32_t stamp = cm->data.data32[2];
                    xcb_convert_selection(c, win, selection, uri_list, prop, stamp != 0u ? stamp : XCB_CURRENT_TIME);
                    xcb_flush(c);
                }
            } else if (type == XCB_SELECTION_NOTIFY) {
                const xcb_selection_notify_event_t *sn = (const xcb_selection_notify_event_t *)ev;
                if (sn->selection == selection && sn->target == uri_list && sn->property != XCB_ATOM_NONE
                    && sn->property == prop && !finished_sent) {
                    accepted = true;
                    xcb_get_property_reply_t *r = xcb_get_property_reply(
                        c, xcb_get_property(c, 1, win, prop, XCB_GET_PROPERTY_TYPE_ANY, 0u, 1024u), NULL);
                    if (r && r->format == 8u) {
                        print_uris((const uint8_t *)xcb_get_property_value(r),
                                   (size_t)xcb_get_property_value_length(r));
                    }
                    free(r);
                    send_msg(c, source, finished, win, 1u, copy, 0u, 0u);
                    finished_sent = true;
                }
            }
            free(ev);
        }
        if (finished_sent) break;
    }
    // The target's verdict: the check reads the URIs above and this line.
    printf("done accepted=%u finished=%u\n", accepted ? 1u : 0u, finished_sent ? 1u : 0u);
    fflush(stdout);
    xcb_disconnect(c);
    return finished_sent ? 0 : 1;
}
