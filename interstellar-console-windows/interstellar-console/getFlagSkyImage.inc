//
// Name: INTERSTELLAR CONSOLE -- Search 0000_xxx and Return Flag on SkyLayer
// Author: Misato Observatory, Wakayama, Japan
// License: GPL (General Public License)
//

// NOTE: The function is assigned inside the guard, not declared,
// because Stellarium 25.x (QJSEngine) does not expose a function
// declared inside a block outside that block.
if (typeof getFlagSkyImage === 'undefined') {

  getFlagSkyImage = function( id_string )
  {

    var arr_objtst = StelSkyLayerMgr.getAllKeys();

    var flag_existence = false;
    if ( 0 <= arr_objtst.indexOf(id_string) ) {
      flag_existence = true;
    }

    return flag_existence;

  };

}

