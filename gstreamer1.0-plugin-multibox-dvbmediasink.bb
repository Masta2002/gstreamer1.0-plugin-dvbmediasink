SUMMARY = "GStreamer sinks for the DVB decoders of Enigma2 receivers"
DESCRIPTION = "dvbvideosink and dvbaudiosink write PES to /dev/dvb/adapter0/video0 and audio0; \
flv2mpeg4 and mpeg4p2unpack prepare streams the decoders do not take as they are."
HOMEPAGE = "https://github.com/oe-alliance/gstreamer1.0-plugin-dvbmediasink"
SECTION = "multimedia"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://COPYING;md5=7fbc338309ac38fefcd64b04bb903e34"

DEPENDS = "glib-2.0-native gstreamer1.0 gstreamer1.0-plugins-base libdca"

GSTVERSION = "1.0"

# oe-alliance-core 6.0: openatv-dev, 6.0-next: 8.0-next
SRC_URI = "git://github.com/oe-alliance/gstreamer1.0-plugin-dvbmediasink;branch=openatv-dev;protocol=https"
SRCREV = "${AUTOREV}"

S = "${WORKDIR}/git"

inherit autotools pkgconfig gitpkgv

PV = "${GSTVERSION}+git"
PKGV = "${GSTVERSION}+git${GITPKGV}"

PACKAGE_ARCH = "${MACHINE_ARCH}"

# DVBMEDIASINK_CONFIG comes from the machine configuration (--with-dts,
# --with-eac3, --with-h265, ...); --with-machine selects the decoder quirks
# of configure.ac. The plugin version is the one of AC_INIT plus the git
# revision of the checkout (gst-inspect-1.0 dvbvideosink).
EXTRA_OECONF = "${DVBMEDIASINK_CONFIG} --with-gstversion=${GSTVERSION} --with-machine=${MACHINE}"

FILES:${PN} = "${libdir}/gstreamer-${GSTVERSION}/*.so* ${sysconfdir}/gstreamer/aactranscode"
FILES:${PN}-dev += "${libdir}/gstreamer-${GSTVERSION}/*.la"
FILES:${PN}-staticdev += "${libdir}/gstreamer-${GSTVERSION}/*.a"
FILES:${PN}-dbg += "${libdir}/gstreamer-${GSTVERSION}/.debug"

# a registry of the old plugins would hide the new ones until it is rebuilt
pkg_preinst:${PN}:prepend () {
	rm -rf /.cache/gstreamer-1.0 /home/root/.cache/gstreamer-1.0
}
