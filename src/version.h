// Single source of truth for the GtaNativeSub version string.
//
// Shown in the in-game panel badge, reported to the loader through the VISE
// plugin info block and written to the log. tools/update_checker.py compares
// the first line of NOTICE.txt with the latest GitHub release tag, so
// NOTICE.txt, installer/engine.ps1 ($script:NsrVersion) and this macro must
// always carry the same value (tests/test_installer.ps1 checks the latter two).
#pragma once

#define NSR_VERSION "0.5.2"
