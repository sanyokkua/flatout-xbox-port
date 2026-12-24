#!/bin/bash
# SPDX-License-Identifier: MIT
# FlatOut 2's upgrade is FlatOut's (both games are in the installer's kit).
exec bash "$(dirname "$0")/../../flatout/installer/before_swap.sh" "$@"
