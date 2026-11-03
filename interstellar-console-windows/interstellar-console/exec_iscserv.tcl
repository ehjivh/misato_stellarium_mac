##########################################################################
##                                                                      ##
##  I N T E R S T E L L A R   C O N S O L E   Exec Iscserv              ##
##                                                                      ##
##            Copyright (C) 2025- Misato Observatory, Wakayama, Japan   ##
##                                                                      ##
##  This software is available under the GPL (General Public License)   ##
##                                                                      ##
##########################################################################

source system-proc.tcl

set v [info patchlevel]
puts "Tcl version is $v."

set this_pid [pid]

catch {kill_process_by_name tclsh $this_pid} ret

after 1000

spawn_bg_tclsh {iscserv.tcl 8091}

