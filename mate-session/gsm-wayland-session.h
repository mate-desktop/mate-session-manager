/* -*- Mode: C; tab-width: 8; indent-tabs-mode: nil; c-basic-offset: 8 -*-
 *
 * Copyright (C) 2026 Kerem Soke
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
 * 02110-1301, USA.
 */

#ifndef __GSM_WAYLAND_SESSION_H__
#define __GSM_WAYLAND_SESSION_H__

#include <glib.h>

G_BEGIN_DECLS

typedef struct _GsmWaylandComponent GsmWaylandComponent;

typedef struct {
        void (*started)   (gpointer data, guint pid, gboolean trusted, const char *reason);
        void (*failed)    (gpointer data, const char *message);
        void (*connected) (gpointer data);
        void (*mapped)    (gpointer data);
        void (*exited)    (gpointer data, int status);
        void (*killed)    (gpointer data, int signal);
} GsmWaylandComponentCallbacks;

typedef enum {
        GSM_WAYLAND_ACTION_LOGOUT = 0,
        GSM_WAYLAND_ACTION_SHUTDOWN,
        GSM_WAYLAND_ACTION_REBOOT,
        GSM_WAYLAND_ACTION_SUSPEND,
        GSM_WAYLAND_ACTION_HIBERNATE,
        GSM_WAYLAND_ACTION_LOCK,
        GSM_WAYLAND_ACTION_SWITCH_USER,
        GSM_WAYLAND_ACTION_SHUTDOWN_DIALOG
} GsmWaylandAction;

typedef void (*GsmWaylandActionFunc) (GsmWaylandAction action, guint mode, gpointer data);
typedef void (*GsmWaylandEndingFunc) (gpointer data);

gboolean             gsm_wayland_session_init                (void);
gboolean             gsm_wayland_session_available           (void);
void                 gsm_wayland_session_set_handlers        (GsmWaylandActionFunc action,
                                                              GsmWaylandEndingFunc ending,
                                                              gpointer             data);
void                 gsm_wayland_session_set_phase           (guint                phase);
void                 gsm_wayland_session_end_session         (void);

GsmWaylandComponent *gsm_wayland_session_launch              (const char                         *desktop_id,
                                                              const char                         *desktop_path,
                                                              char                              **argv,
                                                              char                              **env,
                                                              const char                         *working_directory,
                                                              gboolean                            required,
                                                              const GsmWaylandComponentCallbacks *callbacks,
                                                              gpointer                            data);
void                 gsm_wayland_component_terminate         (GsmWaylandComponent *component,
                                                              gboolean             kill);
void                 gsm_wayland_component_free              (GsmWaylandComponent *component);

G_END_DECLS

#endif /* __GSM_WAYLAND_SESSION_H__ */
