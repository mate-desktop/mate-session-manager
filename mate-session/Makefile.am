bin_PROGRAMS = mate-session
noinst_LTLIBRARIES = libgsmutil.la
noinst_PROGRAMS = 		\
	test-client-dbus	\
	test-inhibit

AM_CPPFLAGS =					\
	$(MATE_SESSION_CFLAGS)		\
	$(WAYLAND_CFLAGS)			\
	$(SYSTEMD_CFLAGS)			\
	$(LIBELOGIND_CFLAGS)			\
	$(DISABLE_DEPRECATED_CFLAGS)

AM_CFLAGS = $(WARN_CFLAGS)

mate_session_SOURCES =				\
	gsm-app.h				\
	gsm-app.c				\
	gsm-autostart-app.h			\
	gsm-autostart-app.c			\
	gsm-wayland-session.h			\
	gsm-wayland-session.c			\
	gsm-client.c				\
	gsm-client.h				\
	gsm-xsmp-client.h			\
	gsm-xsmp-client.c			\
	gsm-dbus-client.h			\
	gsm-dbus-client.c			\
	gsm-consolekit.c			\
	gsm-consolekit.h			\
	gsm-systemd.c 				\
	gsm-systemd.h				\
	gsm-logout-dialog.h			\
	gsm-logout-dialog.c			\
	gsm-inhibit-dialog.h			\
	gsm-inhibit-dialog.c			\
	gs-idle-monitor.h			\
	gs-idle-monitor.c			\
	gsm-presence.h				\
	gsm-presence.c				\
	mdm.h					\
	mdm.c					\
	mdm-signal-handler.h			\
	mdm-signal-handler.c			\
	mdm-log.h				\
	mdm-log.c				\
	msm-gnome.c				\
	msm-gnome.h				\
	main.c					\
	gsm-store.h				\
	gsm-store.c				\
	gsm-inhibitor.h				\
	gsm-inhibitor.c				\
	gsm-manager.c				\
	gsm-manager.h				\
	gsm-session-save.c			\
	gsm-session-save.h			\
	gsm-xsmp-server.c			\
	gsm-xsmp-server.h           \
	$(BUILT_SOURCES)

mate_session_CPPFLAGS =			\
	$(AM_CPPFLAGS)				\
	$(X11_CFLAGS)                           \
	$(SM_CFLAGS)				\
	$(ICE_CFLAGS)				\
	$(XEXT_CFLAGS)				\
	$(LIBCANBERRA_CFLAGS)			\
	-I$(top_srcdir)/mate-submodules/libegg			\
	-DLOCALE_DIR=\""$(datadir)/locale"\"	\
	-DDATA_DIR=\""$(datadir)/mate-session"\" \
	-DLIBEXECDIR=\"$(libexecdir)\"		\
	-DGTKBUILDER_DIR=\""$(pkgdatadir)"\"	\
	-DI_KNOW_THE_DEVICEKIT_POWER_API_IS_SUBJECT_TO_CHANGE

mate_session_LDADD =				\
	libgsmutil.la 				\
	$(X11_LIBS)                             \
	$(top_builddir)/mate-submodules/libegg/libegg.la \
	$(SM_LIBS)				\
	$(ICE_LIBS)				\
	$(XRENDER_LIBS)				\
	$(XTEST_LIBS)				\
	$(XEXT_LIBS)				\
	$(WAYLAND_LIBS)				\
	$(MATE_SESSION_LIBS)			\
	$(SYSTEMD_LIBS)				\
	$(LIBELOGIND_LIBS)			\
	$(EXECINFO_LIBS)			\
	$(LIBCANBERRA_LIBS)

libgsmutil_la_SOURCES =				\
	gsm-util.c				\
	gsm-util.h

libgsmutil_la_LIBADD = 				\
	$(MATE_SESSION_LIBS)

test_inhibit_SOURCES = test-inhibit.c
test_inhibit_LDADD = $(MATE_SESSION_LIBS)

test_client_dbus_SOURCES = test-client-dbus.c
test_client_dbus_LDADD = $(MATE_SESSION_LIBS)

org.gnome.SessionManager.App.h: org.gnome.SessionManager.App.xml Makefile.am
	$(AM_V_GEN) gdbus-codegen --interface-prefix org.gnome.SessionManager.App. \
	--generate-c-code org.gnome.SessionManager.App \
	--c-namespace Gsm \
	--annotate "org.gnome.SessionManager.App" "org.gtk.GDBus.C.Name" ExportedApp \
	$(srcdir)/org.gnome.SessionManager.App.xml
org.gnome.SessionManager.App.c: org.gnome.SessionManager.App.h
	@: # generated as a side-effect

gsm-marshal.c: gsm-marshal.list
	$(AM_V_GEN)echo "#include \"gsm-marshal.h\"" > $@ && \
	$(GLIB_GENMARSHAL) $< --prefix=gsm_marshal --body >> $@

gsm-marshal.h: gsm-marshal.list
	$(AM_V_GEN)$(GLIB_GENMARSHAL) $< --prefix=gsm_marshal --header > $@

gsm-manager-glue.h: org.gnome.SessionManager.xml Makefile.am
	$(AM_V_GEN)dbus-binding-tool --prefix=gsm_manager --mode=glib-server --output=gsm-manager-glue.h $(srcdir)/org.gnome.SessionManager.xml

gsm-client-glue.h: org.gnome.SessionManager.Client.xml Makefile.am
	$(AM_V_GEN)dbus-binding-tool --prefix=gsm_client --mode=glib-server --output=gsm-client-glue.h $(srcdir)/org.gnome.SessionManager.Client.xml

gsm-inhibitor-glue.h: org.gnome.SessionManager.Inhibitor.xml Makefile.am
	$(AM_V_GEN)dbus-binding-tool --prefix=gsm_inhibitor --mode=glib-server --output=gsm-inhibitor-glue.h $(srcdir)/org.gnome.SessionManager.Inhibitor.xml

gsm-presence-glue.h: org.gnome.SessionManager.Presence.xml Makefile.am
	$(AM_V_GEN)dbus-binding-tool --prefix=gsm_presence --mode=glib-server --output=gsm-presence-glue.h $(srcdir)/org.gnome.SessionManager.Presence.xml

BUILT_SOURCES =			\
	gsm-marshal.c		\
	gsm-marshal.h		\
	org.gnome.SessionManager.App.h		\
	org.gnome.SessionManager.App.c		\
	gsm-manager-glue.h	\
	gsm-presence-glue.h	\
	gsm-inhibitor-glue.h	\
	gsm-client-glue.h

if HAVE_WAYLAND
wayland_idle_protocol_sources =	\
	ext-idle-notify-v1-client.c	\
	ext-idle-notify-v1-client.h

ext-idle-notify-v1-client.h: Makefile
	$(AM_V_GEN)$(WAYLAND_SCANNER) client-header "$(WAYLAND_IDLE_NOTIFY_XML)" $@

ext-idle-notify-v1-client.c: Makefile
	$(AM_V_GEN)$(WAYLAND_SCANNER) private-code "$(WAYLAND_IDLE_NOTIFY_XML)" $@

BUILT_SOURCES += $(wayland_idle_protocol_sources)

wayland_session_protocol_sources =	\
	mate-session-manager-v1-client.c	\
	mate-session-manager-v1-client.h

mate-session-manager-v1-client.h: $(srcdir)/mate-session-manager-v1.xml
	$(AM_V_GEN)$(WAYLAND_SCANNER) client-header $< $@

mate-session-manager-v1-client.c: $(srcdir)/mate-session-manager-v1.xml
	$(AM_V_GEN)$(WAYLAND_SCANNER) private-code $< $@

BUILT_SOURCES += $(wayland_session_protocol_sources)
endif

EXTRA_DIST =						\
	README						\
	mate-session-manager-v1.xml			\
	gsm-marshal.list				\
	org.gnome.SessionManager.xml			\
	org.gnome.SessionManager.App.xml		\
	org.gnome.SessionManager.Client.xml		\
	org.gnome.SessionManager.ClientPrivate.xml	\
	org.gnome.SessionManager.Inhibitor.xml		\
	org.gnome.SessionManager.Presence.xml

CLEANFILES =	\
	$(BUILT_SOURCES)

-include $(top_srcdir)/git.mk
