##########################################################################
##                                                                      ##
##  I N T E R S T E L L A R   C O N S O L E  Control a Window           ##
##             Copyright (C) 2025- Misato Observatory, Wakayama, Japan  ##
##                                                                      ##
##  This software is available under the GPL (General Public License)   ##
##                                                                      ##
##########################################################################
#
# Maximize window of stellarium.exe and SetForeground it:
#  > show_window.ps1 3 1 process stellarium
#
# Hide window titled "Mitaka":
#  > show_window.ps1 6 0 title Mitaka
#
# Show window titled "Mitaka" and SetForeground it:
#  > show_window.ps1 9 1 title Mitaka
#
##########################################################################

# Win32 API functions

Add-Type @"
using System;
using System.Runtime.InteropServices;

public class Win32 {

    [DllImport("user32.dll", SetLastError = true)]
    public static extern IntPtr FindWindow(string lpClassName, string lpWindowName);

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);

    [DllImport("user32.dll")]
    public static extern bool SetForegroundWindow(IntPtr hWnd);

}
"@

################################################################

#
# Get Window Handle
#

# This returns first Window Handle
function get_first_hwnd( $process_name ) {

  $info = Get-Process -Name $process_name -ErrorAction SilentlyContinue | Select-Object -First 1

  if ( -not $info ) {
    $ret_hwnd = [IntPtr]::Zero
  } else {
    $ret_hwnd = $info.MainWindowHandle
  }

  return $ret_hwnd

}

function get_first_hwnd_by_window_title( $window_title ) {

  # Method 1
  $info = Get-Process | Where-Object { $_.MainWindowTitle -eq $window_title } | Select-Object -First 1
  
  if ( -not $info ) {
    $ret_hwnd = [IntPtr]::Zero
  } else {
    $ret_hwnd = $info.MainWindowHandle
  }

  # Method 2
  #$ret_hwnd = [Win32]::FindWindow($null, $window_title)

  return $ret_hwnd

}

################################################################

#
# MAIN
#

# 3: MAXIMIZE
# 6: HIDE
# 9: SHOW
$show_flag = $args[0]

# SetForeground: 0 or 1
$fg_flag = $args[1]

$method = $args[2]
$name = $args[3]

########

if ( $method -eq "title" ) {
  $hwnd = get_first_hwnd_by_window_title $name
} else {
  $hwnd = get_first_hwnd $name
}

if ( $hwnd -ne [IntPtr]::Zero ) {

  $v = [int]$show_flag
  $result = [Win32]::ShowWindow($hwnd, $v)

  if ( $fg_flag -eq "1" ) {
    $result = [Win32]::SetForegroundWindow($hwnd)
  }

}

