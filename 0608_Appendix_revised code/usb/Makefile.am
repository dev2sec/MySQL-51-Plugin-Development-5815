pkgplugindir=$(pkglibdir)/plugin

AM_LDFLAGS=-module -rpath $(pkgplugindir) -L$(top_builddir)/libservices -lmysqlservices
AM_CPPFLAGS=-DMYSQL_DYNAMIC_PLUGIN -I$(top_srcdir)/include

pkgplugin_LTLIBRARIES= usbsn.la
usbsn_la_SOURCES= usbsn.c

EXTRA_DIST= plug.in

