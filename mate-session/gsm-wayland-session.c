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

#include "config.h"

#include <string.h>

#include <gdk/gdk.h>

#include "gsm-util.h"
#include "gsm-wayland-session.h"

#if defined (HAVE_MATE_SESSION_PROTOCOL) && defined (GDK_WINDOWING_WAYLAND)
#include <gdk/gdkwayland.h>
#include "mate-session-manager-v1-client.h"

struct _GsmWaylandComponent {
        struct mate_session_component_v1   *proxy;
        GsmWaylandComponentCallbacks        callbacks;
        gpointer                            data;
};

static struct {
        struct wl_display               *display;
        struct mate_session_manager_v1  *manager;
        guint                            capabilities;
        gboolean                         ready;
        gboolean                         x11;
        GsmWaylandActionFunc             action;
        GsmWaylandEndingFunc             ending;
        gpointer                         data;
        gboolean                         phase_sent;
        guint                            phase;
} session;

static void
component_started (void                             *data,
                   struct mate_session_component_v1 *proxy,
                   uint32_t                          pid,
                   uint32_t                          trust,
                   const char                       *reason)
{
        GsmWaylandComponent *component = data;

        if (component->callbacks.started != NULL)
                component->callbacks.started (component->data, pid,
                                              trust == MATE_SESSION_COMPONENT_V1_TRUST_TRUSTED,
                                              reason);
}

static void
component_failed (void                             *data,
                  struct mate_session_component_v1 *proxy,
                  uint32_t                          failure,
                  const char                       *message)
{
        GsmWaylandComponent *component = data;

        if (component->callbacks.failed != NULL)
                component->callbacks.failed (component->data, message);
}

static void
component_connected (void                             *data,
                     struct mate_session_component_v1 *proxy)
{
        GsmWaylandComponent *component = data;

        if (component->callbacks.connected != NULL)
                component->callbacks.connected (component->data);
}

static void
component_mapped (void                             *data,
                  struct mate_session_component_v1 *proxy)
{
        GsmWaylandComponent *component = data;

        if (component->callbacks.mapped != NULL)
                component->callbacks.mapped (component->data);
}

static void
component_exited (void                             *data,
                  struct mate_session_component_v1 *proxy,
                  int32_t                           status)
{
        GsmWaylandComponent *component = data;

        if (component->callbacks.exited != NULL)
                component->callbacks.exited (component->data, status);
}

static void
component_killed (void                             *data,
                  struct mate_session_component_v1 *proxy,
                  int32_t                           signal)
{
        GsmWaylandComponent *component = data;

        if (component->callbacks.killed != NULL)
                component->callbacks.killed (component->data, signal);
}

static const struct mate_session_component_v1_listener component_listener = {
        component_started,
        component_failed,
        component_connected,
        component_mapped,
        component_exited,
        component_killed,
};

static void
manager_capabilities (void                           *data,
                      struct mate_session_manager_v1 *manager,
                      uint32_t                        capabilities)
{
        session.capabilities = capabilities;
}

static void
manager_compositor_ready (void                           *data,
                          struct mate_session_manager_v1 *manager)
{
        session.ready = TRUE;
}

static void
manager_x11_ready (void                           *data,
                   struct mate_session_manager_v1 *manager,
                   const char                     *display)
{
        g_debug ("GsmWaylandSession: X11 clients use %s", display);
        session.x11 = TRUE;
        gsm_util_setenv ("DISPLAY", display);
}

static void
manager_x11_unavailable (void                           *data,
                         struct mate_session_manager_v1 *manager,
                         uint32_t                        reason)
{
        g_debug ("GsmWaylandSession: no X11 (%u)", reason);
        session.x11 = FALSE;
}

static void
manager_action_requested (void                           *data,
                          struct mate_session_manager_v1 *manager,
                          uint32_t                        action,
                          uint32_t                        mode)
{
        if (session.action != NULL)
                session.action ((GsmWaylandAction) action, mode, session.data);
}

static void
manager_ending (void                           *data,
                struct mate_session_manager_v1 *manager)
{
        if (session.ending != NULL)
                session.ending (session.data);
}

static const struct mate_session_manager_v1_listener manager_listener = {
        manager_capabilities,
        manager_compositor_ready,
        manager_x11_ready,
        manager_x11_unavailable,
        manager_action_requested,
        manager_ending,
};

static void
registry_global (void               *data,
                 struct wl_registry *registry,
                 uint32_t            name,
                 const char         *interface,
                 uint32_t            version)
{
        if (strcmp (interface, mate_session_manager_v1_interface.name) == 0
            && session.manager == NULL) {
                session.manager = wl_registry_bind (registry, name,
                                                    &mate_session_manager_v1_interface, 1);
                mate_session_manager_v1_add_listener (session.manager, &manager_listener, NULL);
        }
}

static void
registry_global_remove (void               *data,
                        struct wl_registry *registry,
                        uint32_t            name)
{
}

static const struct wl_registry_listener registry_listener = {
        registry_global,
        registry_global_remove,
};

gboolean
gsm_wayland_session_init (void)
{
        GdkDisplay            *gdk;
        struct wl_display     *wrapper;
        struct wl_event_queue *queue;
        struct wl_registry    *registry;

        if (session.manager != NULL)
                return session.ready;

        gdk = gdk_display_get_default ();
        if (gdk == NULL || !GDK_IS_WAYLAND_DISPLAY (gdk))
                return FALSE;

        session.display = gdk_wayland_display_get_wl_display (gdk);
        queue = wl_display_create_queue (session.display);
        wrapper = wl_proxy_create_wrapper (session.display);
        wl_proxy_set_queue ((struct wl_proxy *) wrapper, queue);
        registry = wl_display_get_registry (wrapper);
        wl_registry_add_listener (registry, &registry_listener, NULL);
        wl_display_roundtrip_queue (session.display, queue);
        if (session.manager != NULL)
                wl_display_roundtrip_queue (session.display, queue);
        wl_registry_destroy (registry);
        wl_proxy_wrapper_destroy (wrapper);

        if (session.manager == NULL) {
                wl_event_queue_destroy (queue);
                g_debug ("GsmWaylandSession: the compositor does not offer %s",
                         mate_session_manager_v1_interface.name);
                return FALSE;
        }

        wl_proxy_set_queue ((struct wl_proxy *) session.manager, NULL);
        wl_event_queue_destroy (queue);

        if (!(session.capabilities & MATE_SESSION_MANAGER_V1_CAPABILITY_LAUNCH)) {
                g_debug ("GsmWaylandSession: the compositor does not start components");
                mate_session_manager_v1_destroy (session.manager);
                session.manager = NULL;
                return FALSE;
        }

        g_debug ("GsmWaylandSession: the compositor starts components (capabilities %u, ready %d)",
                 session.capabilities, session.ready);
        return TRUE;
}

gboolean
gsm_wayland_session_available (void)
{
        return session.manager != NULL;
}

void
gsm_wayland_session_set_handlers (GsmWaylandActionFunc action,
                                  GsmWaylandEndingFunc ending,
                                  gpointer             data)
{
        session.action = action;
        session.ending = ending;
        session.data = data;
}

void
gsm_wayland_session_set_phase (guint phase)
{
        if (session.manager == NULL)
                return;
        if (session.phase_sent && phase <= session.phase)
                return;
        session.phase_sent = TRUE;
        session.phase = phase;
        mate_session_manager_v1_set_phase (session.manager, phase);
        wl_display_flush (session.display);
}

void
gsm_wayland_session_end_session (void)
{
        if (session.manager == NULL)
                return;
        mate_session_manager_v1_end_session (session.manager);
        mate_session_manager_v1_destroy (session.manager);
        session.manager = NULL;
        wl_display_flush (session.display);
}

GsmWaylandComponent *
gsm_wayland_session_launch (const char                         *desktop_id,
                            const char                         *desktop_path,
                            char                              **argv,
                            char                              **env,
                            const char                         *working_directory,
                            gboolean                            required,
                            const GsmWaylandComponentCallbacks *callbacks,
                            gpointer                            data)
{
        GsmWaylandComponent *component;
        guint                i;

        g_return_val_if_fail (session.manager != NULL, NULL);
        g_return_val_if_fail (argv != NULL && argv[0] != NULL, NULL);

        component = g_new0 (GsmWaylandComponent, 1);
        component->callbacks = *callbacks;
        component->data = data;
        component->proxy = mate_session_manager_v1_create_component (session.manager);
        mate_session_component_v1_add_listener (component->proxy, &component_listener, component);

        if (desktop_id != NULL && desktop_path != NULL)
                mate_session_component_v1_set_desktop_entry (component->proxy, desktop_id, desktop_path);
        for (i = 0; argv[i] != NULL; i++)
                mate_session_component_v1_add_argument (component->proxy, argv[i]);
        for (i = 0; env != NULL && env[i] != NULL; i++) {
                char **pair = g_strsplit (env[i], "=", 2);

                if (pair[0] != NULL && pair[1] != NULL)
                        mate_session_component_v1_set_environment (component->proxy, pair[0], pair[1]);
                g_strfreev (pair);
        }
        if (working_directory != NULL && working_directory[0] != '\0')
                mate_session_component_v1_set_working_directory (component->proxy, working_directory);
        mate_session_component_v1_set_flags (component->proxy,
                                             required ? MATE_SESSION_COMPONENT_V1_FLAGS_REQUIRED : 0);
        mate_session_component_v1_start (component->proxy);
        wl_display_flush (session.display);

        return component;
}

void
gsm_wayland_component_terminate (GsmWaylandComponent *component,
                                 gboolean             kill)
{
        g_return_if_fail (component != NULL);

        mate_session_component_v1_terminate (component->proxy,
                                             kill ? MATE_SESSION_COMPONENT_V1_SIGNAL_KILL
                                                  : MATE_SESSION_COMPONENT_V1_SIGNAL_TERMINATE);
        wl_display_flush (session.display);
}

void
gsm_wayland_component_free (GsmWaylandComponent *component)
{
        if (component == NULL)
                return;
        mate_session_component_v1_destroy (component->proxy);
        if (session.display != NULL)
                wl_display_flush (session.display);
        g_free (component);
}

#else

gboolean
gsm_wayland_session_init (void)
{
        return FALSE;
}

gboolean
gsm_wayland_session_available (void)
{
        return FALSE;
}

void
gsm_wayland_session_set_handlers (GsmWaylandActionFunc action,
                                  GsmWaylandEndingFunc ending,
                                  gpointer             data)
{
}

void
gsm_wayland_session_set_phase (guint phase)
{
}

void
gsm_wayland_session_end_session (void)
{
}

GsmWaylandComponent *
gsm_wayland_session_launch (const char                         *desktop_id,
                            const char                         *desktop_path,
                            char                              **argv,
                            char                              **env,
                            const char                         *working_directory,
                            gboolean                            required,
                            const GsmWaylandComponentCallbacks *callbacks,
                            gpointer                            data)
{
        return NULL;
}

void
gsm_wayland_component_terminate (GsmWaylandComponent *component,
                                 gboolean             kill)
{
}

void
gsm_wayland_component_free (GsmWaylandComponent *component)
{
}

#endif
