pkgplugindir =		$(pkglibdir)/plugin
INCLUDES =              -I$(top_srcdir)/include -I$(top_builddir)/include \
			-I$(top_srcdir)/sql

noinst_HEADERS =	ha_tocab.h

EXTRA_LTLIBRARIES =	ha_tocab.la
pkgplugin_LTLIBRARIES =	@plugin_tocab_shared_target@
ha_tocab_la_LDFLAGS =	-module -rpath $(pkgplugindir)
ha_tocab_la_CXXFLAGS=	-DMYSQL_DYNAMIC_PLUGIN
ha_tocab_la_SOURCES =	ha_tocab.cc

EXTRA_LIBRARIES =	libha_tocab.a
noinst_LIBRARIES =	@plugin_tocab_static_target@
libha_tocab_a_SOURCES=	ha_tocab.cc

EXTRA_DIST =		plug.in

