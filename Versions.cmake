# JTDX-VU version (what the operator sees: title, About, Info.plist, PSK Reporter,
# the zip names). Test builds before a release are X.Y.Z-rcN; the release is X.Y.Z.
set (JTDXVU_VERSION 0.7.8-rc5)

# Shown after the version by Qt 6 builds only (title, About, Info.plist, zip
# names), so a test build is not taken for the Qt 5 release of the same number.
# Not part of JTDXVU_VERSION: the update check must still read a plain X.Y.Z-rcN.
# Change it with every Qt 6 test build that behaves differently.
set (JTDXVU_QT6_LABEL "-qt6-utcfix")

# Version number components (upstream JTDX base, left as released)
set (WSJTX_VERSION_MAJOR 2)
set (WSJTX_VERSION_MINOR 2)
set (WSJTX_VERSION_32A 0)
set (WSJTX_VERSION_SUB 159)
set (WSJTX_RC 0)		 # release candidate number, comment out or zero for development versions
set (WSJTX_VERSION_IS_RELEASE 1) # set to 1 for final release build
