# plugindir is set in configure

plugin_LTLIBRARIES = libgstdvbaudiosink.la
if HAVE_VIDEOSINK
# the unpacker and the H.263 converter feed the video sink
plugin_LTLIBRARIES += libgstdvbvideosink.la libgstmpeg4p2unpack.la libgstflv2mpeg4.la
endif

# for the next set of variables, rename the prefix if you renamed the .la

# sources used to compile this plug-in
libgstdvbvideosink_la_SOURCES = gstdvbvideosink.c common.c
libgstdvbaudiosink_la_SOURCES = gstdvbaudiosink.c common.c

# flags used to compile this plugin
# add other _CFLAGS and _LIBS as needed
libgstdvbvideosink_la_CFLAGS = $(GST_CFLAGS) $(GST_PLUGINS_BASE_CFLAGS) $(GST_BASE_CFLAGS) $(ORC_CFLAGS)
libgstdvbvideosink_la_LIBADD = $(GST_LIBS) -lgstbase-$(GST_MAJORMINOR) $(GST_PLUGINS_BASE_LIBS) $(GST_BASE_LIBS)
libgstdvbvideosink_la_LDFLAGS = $(GST_PLUGIN_LDFLAGS)

libgstdvbaudiosink_la_CFLAGS = $(GST_CFLAGS) $(GST_PLUGINS_BASE_CFLAGS) $(GST_BASE_CFLAGS) $(ORC_CFLAGS)
libgstdvbaudiosink_la_LIBADD = $(GST_LIBS) -lgstbase-$(GST_MAJORMINOR) $(GST_PLUGINS_BASE_LIBS) $(GST_BASE_LIBS)
libgstdvbaudiosink_la_LDFLAGS = $(GST_PLUGIN_LDFLAGS)

# headers we need but don't want installed
noinst_HEADERS = gstdvbvideosink.h gstdvbaudiosink.h gstdtsdownmix.h gstmpeg4p2unpack.h dtsframe.h

libgstmpeg4p2unpack_la_SOURCES = gstmpeg4p2unpack.c

libgstmpeg4p2unpack_la_CFLAGS = $(GST_CFLAGS)
libgstmpeg4p2unpack_la_LIBADD = $(GST_LIBS) -lgstbase-$(GST_MAJORMINOR)
libgstmpeg4p2unpack_la_LDFLAGS = $(GST_PLUGIN_LDFLAGS)

libgstflv2mpeg4_la_SOURCES = gstflv2mpeg4.c \
	flv2mpeg4/src/flv2mpeg4.c flv2mpeg4/src/flvdecoder.c flv2mpeg4/src/m4vencode.c flv2mpeg4/src/dcprediction.c
libgstflv2mpeg4_la_CFLAGS = $(GST_CFLAGS)
libgstflv2mpeg4_la_LIBADD = $(GST_LIBS)
libgstflv2mpeg4_la_LDFLAGS = $(GST_PLUGIN_LDFLAGS)

if HAVE_DTSDOWNMIX
plugin_LTLIBRARIES += libgstdtsdownmix.la

libgstdtsdownmix_la_SOURCES = gstdtsdownmix.c common.c

libgstdtsdownmix_la_CFLAGS = $(GST_CFLAGS) $(GST_PLUGINS_BASE_CFLAGS) $(GST_BASE_CFLAGS) $(ORC_CFLAGS)
libgstdtsdownmix_la_LIBADD = $(GST_LIBS) -lgstbase-$(GST_MAJORMINOR) $(DTS_LIBS) $(GST_PLUGINS_BASE_LIBS) $(GST_BASE_LIBS) -lgstaudio-$(GST_MAJORMINOR)
libgstdtsdownmix_la_LDFLAGS = $(GST_PLUGIN_LDFLAGS)
libgstdtsdownmix_la_LIBTOOLFLAGS = $(GST_PLUGIN_LIBTOOLFLAGS)
endif
