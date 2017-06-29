pkgplugindir =		$(pkglibdir)/plugin
INCLUDES =              -I$(top_srcdir)/include -I$(top_builddir)/include \
			-I$(top_srcdir)/sql

pkgplugin_LTLIBRARIES =	@plugin_html_shared_target@
ha_html_la_LDFLAGS =	-module -rpath $(pkgplugindir)
ha_html_la_CXXFLAGS=	-DMYSQL_DYNAMIC_PLUGIN
ha_html_la_SOURCES =	ha_html.cc htmlutils.cc

noinst_LIBRARIES =	@plugin_html_static_target@
libha_html_a_SOURCES=	ha_html.cc htmlutils.cc

EXTRA_LTLIBRARIES =	ha_html.la
EXTRA_LIBRARIES =	libha_html.a

noinst_HEADERS =	ha_html.h
EXTRA_DIST =		CMakeLists.txt plug.in

