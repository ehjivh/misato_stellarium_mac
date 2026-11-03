#########################################################################
##                                                                     ##
##  I N T E R S T E L L A R   C O N S O L E                            ##
##            Copyright (C) 2025- Misato Observatory, Wakayama, Japan  ##
##                                                                     ##
##  This software is available under the GPL (General Public License)  ##
##                                                                     ##
#########################################################################

####################################################################
##                                                                ##
##     S Y S T E M - D E P E N D E N T    P R O C E D U R E S     ##
##                                                                ##
####################################################################

set TCLSRC_ENCODING utf-8
#set TCLSRC_ENCODING cp932

####################################################################

#
# URL of Stellarium Service
#
set stellarium_url "http://localhost:8090"
set iscserv_url    "http://localhost:8091"

#
# Get OS name
#
proc get_os_name {} {

  set os_name ""
  if { [info exists ::android] } {
    set os_name "Android"
  } elseif { [info exists ::env(OS)] } {
    set os_name $::env(OS)
  }

  if { $os_name eq "" } {
    # Check Android
    #set str_uname_r [exec -ignorestderr uname -r]
    # split a string like "6.6.30-android15-6-xxxxxxxxxxxxx"
    #set elms [split $str_uname_r "-"]
    #set len_elms [llength $elms]
    #for {set i 0} {$i < $len_elms} {incr i} {
    #  set el [string tolower [lindex $elms $i]]
    #  if { [string range $el 0 6] eq "android" } {
    #    set os_name "Android"
    #    break
    #  }
    #}
    # Linux, Darwin, etc.
    if { $os_name eq "" } {
      set os_name [exec -ignorestderr uname]
    }
  }
  if { $os_name eq "" } {
    set os_name "Unknown OS"
  }

  return $os_name

}

#
# Get Stellarium executable file
#
proc get_stellarium_executable_file {} {

  set os_name [get_os_name]
  if { $os_name eq "Darwin" } {
    set path_ret "/Applications/Stellarium.app/Contents/MacOS/stellarium"
  } else {
    set path_ret "C:/Program Files/Stellarium/stellarium.exe"
  }

  return $path_ret

}

#
# Get Stellarium output directory name
#
proc get_stellarium_io_directory {} {

  set os_name [get_os_name]
  if { [string range $os_name 0 6] eq "Windows" } {
    set path_raw $::env(HOMEDRIVE)
    append path_raw $::env(HOMEPATH)
    append path_raw "/AppData/Roaming/Stellarium"
  } elseif { $os_name eq "Darwin" } {
    set path_raw "$::env(HOME)/Library/Application Support/Stellarium"
  } else {
    set path_raw ""
  }

  set path_ret [regsub -all {\\} $path_raw {/}]

  return $path_ret

}

#
# Get Stellarium ISC script directory name
#
proc get_stellarium_isc_script_directory_name {} {

  set ret_string "interstellar-console"

  if { [catch {open "localConfig.ssc" r} fid] } {
    # ERROR: returns ""
    set ret_string ""
  } else {
    while { [gets $fid line] >= 0 } {
      set status [regexp -- {^[ ]*const[ ]+([A-Za-z0-9_]+)[ ]*[=][ ]*["]([^"]+)["]} $line match s0 s1]
      if { $status == 1 && $s0 eq "stellarium_script_dir" } {
        set ret_string $s1
        break
      }
      set status [regexp -- {^[ ]*var[ ]+([A-Za-z0-9_]+)[ ]*[=][ ]*["]([^"]+)["]} $line match s0 s1]
      if { $status == 1 && $s0 eq "stellarium_script_dir" } {
        set ret_string $s1
        break
      }
    }
    close $fid
  }

  return $ret_string

}


####################################################################
##  OS-dependent process / window handling (Windows and macOS)    ##
####################################################################

#
# Returns 1 when running on Windows
#
proc is_windows_os {} {

  return [expr { [string range [get_os_name] 0 6] eq "Windows" }]

}

#
# Kill processes by name.
#  proc_name  : process name without extension ("stellarium", "tclsh", "wish")
#  exclude_pid: PID not to be killed (optional)
#
proc kill_process_by_name { proc_name {exclude_pid ""} } {

  if { [is_windows_os] } {
    set cmd [list taskkill /F /im "${proc_name}.exe"]
    if { $exclude_pid ne "" } {
      lappend cmd /fi "PID ne $exclude_pid"
    }
    lappend cmd 2>@1
    catch {exec {*}$cmd} ret
    return $ret
  }

  # macOS / Unix: match the executable name of argv[0] (case-insensitive)
  # e.g. ".../MacOS/stellarium", "/opt/homebrew/bin/tclsh", ".../Wish"
  set pattern "(^|/)${proc_name}\[0-9.\]*( |\$)"
  set self_pid [pid]
  catch {exec pgrep -if $pattern} out
  foreach p [split $out "\n"] {
    set p [string trim $p]
    if { ![string is integer -strict $p] } {
      continue
    }
    if { $p == $self_pid || $p eq $exclude_pid } {
      continue
    }
    catch {exec kill -9 $p 2>@1}
  }

  return ""

}

#
# Kill a process by PID.
#
proc kill_process_by_pid { target_pid } {

  if { [is_windows_os] } {
    catch {exec taskkill /F /pid $target_pid 2>@1} ret
  } else {
    catch {exec kill -9 $target_pid 2>@1} ret
  }

  return $ret

}

#
# Start tclsh in the background.
#  script_and_args: list such as {iscserv.tcl 8091}
#
proc spawn_bg_tclsh { script_and_args } {

  global TCLSRC_ENCODING

  if { [is_windows_os] } {
    exec -ignorestderr cmd.exe /c start /min tclsh.exe -encoding $TCLSRC_ENCODING {*}$script_and_args &
  } else {
    exec -ignorestderr tclsh -encoding $TCLSRC_ENCODING {*}$script_and_args > /dev/null 2>@1 &
  }

}

#
# Open a directory with the file manager (Explorer / Finder).
#
proc open_file_manager { target_dir } {

  if { [is_windows_os] } {
    exec explorer.exe $target_dir &
  } else {
    exec open $target_dir &
  }

}

#
# Control the window of Stellarium.
#  action: "maximize" | "minimize" (hide) | "restore" (show and raise)
#
proc control_stellarium_window { action } {

  if { [is_windows_os] } {
    switch -- $action {
      maximize { set args_ps "3 1" }
      minimize { set args_ps "6 0" }
      restore  { set args_ps "9 1" }
      default  { return }
    }
    exec -ignorestderr cmd.exe /c start /min powershell.exe -WindowStyle Hidden -NoLogo -ExecutionPolicy Bypass -File show_window.ps1 {*}$args_ps process stellarium &
    return
  }

  # macOS: AppleScript via System Events
  # (Terminal / wish requires "Accessibility" permission in System Settings)
  set pn "stellarium"
  switch -- $action {
    maximize {
      set lines [list \
        "tell application \"System Events\"" \
        "  tell process \"$pn\"" \
        "    set visible to true" \
        "    set frontmost to true" \
        "    try" \
        "      set value of attribute \"AXFullScreen\" of window 1 to true" \
        "    end try" \
        "  end tell" \
        "end tell"]
    }
    minimize {
      set lines [list \
        "tell application \"System Events\"" \
        "  set visible of process \"$pn\" to false" \
        "end tell"]
    }
    restore {
      set lines [list \
        "tell application \"System Events\"" \
        "  tell process \"$pn\"" \
        "    set visible to true" \
        "    set frontmost to true" \
        "  end tell" \
        "end tell"]
    }
    default { return }
  }
  set cmd [list osascript]
  foreach l $lines {
    lappend cmd -e $l
  }
  catch {exec -ignorestderr {*}$cmd > /dev/null 2>@1 &}

}
