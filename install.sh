#!/bin/sh

d=$(pwd)
if [ -f /usr/local/bin/serve ]; then
    rm /usr/local/bin/serve
fi
ln -s ${d}/serve /usr/local/bin/serve
