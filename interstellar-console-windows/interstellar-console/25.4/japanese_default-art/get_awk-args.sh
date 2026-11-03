#!/bin/sh

UNAME=`uname | cut -b -10`
if [ "$UNAME" = "Windows_NT" ]; then
  echo ""
else
  echo "-b"
fi

