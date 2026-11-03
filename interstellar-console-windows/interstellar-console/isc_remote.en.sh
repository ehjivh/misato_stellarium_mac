#!/bin/sh

DIR=`dirname $0`
if [ "$DIR" != "" ]; then
  cd $DIR
fi

wish misato-gui.tcl -lang en &

