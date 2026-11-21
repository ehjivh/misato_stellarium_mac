//
// Name: INTERSTELLAR CONSOLE -- Return Flag of Save AppLanguage
// Author: Misato Observatory, Wakayama, Japan
// License: GPL (General Public License)
//

// NOTE: The function is assigned inside the guard, not declared,
// because Stellarium 25.x (QJSEngine) does not expose a function
// declared inside a block outside that block.
if (typeof getFlagSaveAppLanguage === 'undefined') {

  getFlagSaveAppLanguage = function()
  {

    var arr_objtst = StelSkyLayerMgr.getAllKeys();

    var flag_existence = false;
    if ( 0 <= arr_objtst.indexOf("0000_save_app_language") ) {
      flag_existence = true;
    }

    return flag_existence;

  };

}

