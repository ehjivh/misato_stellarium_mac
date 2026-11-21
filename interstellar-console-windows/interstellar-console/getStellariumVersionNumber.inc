//
// Name: INTERSTELLAR CONSOLE -- Return Version Number of Stellarium
// Author: Misato Observatory, Wakayama, Japan
// License: GPL (General Public License)
//

// NOTE: The function is assigned inside the guard, not declared,
// because Stellarium 25.x (QJSEngine) does not expose a function
// declared inside a block outside that block.
if (typeof getStellariumVersionNumber === 'undefined') {

  getStellariumVersionNumber = function()
  {

    var v = 24;

    if ( !(typeof ConstellationMgr.setFlagZodiac === 'undefined') ) {
      v = 25;
    }

    return v;

  };

}

