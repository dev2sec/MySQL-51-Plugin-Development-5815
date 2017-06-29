pkgplugindir=$(pkglibdir)/plugin

AM_LDFLAGS=-module -rpath $(pkgplugindir) -L$(top_builddir)/libservices -lmysqlservices
AM_CPPFLAGS=-DMYSQL_DYNAMIC_PLUGIN -I$(top_srcdir)/include

pkgplugin_LTLIBRARIES= securlog.la
securlog_la_SOURCES= securlog.c

EXTRA_DIST= plug.in

