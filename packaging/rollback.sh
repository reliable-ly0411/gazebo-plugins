#!/usr/bin/env sh
# SPDX-License-Identifier: Apache-2.0
set -eu
bundle=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
exec python3 "$bundle/jetty_plugins.py" rollback "$@"
