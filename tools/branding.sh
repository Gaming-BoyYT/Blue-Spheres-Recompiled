#!/bin/bash
set -eu
mkdir -p build
xxd -i assets/star.png >build/branding.inc
xxd -i assets/wordmark.png >>build/branding.inc
