#!/bin/sh
# Use after a successful build; normal Play.command rebuilds changed sources.
cd "$(dirname "$0")" || exit 1
exec /usr/bin/python3 Tools/unreal.py play --ready
