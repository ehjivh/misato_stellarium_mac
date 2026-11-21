//
// Name: INTERSTELLAR CONSOLE -- Zoom to DSO
// Author: Misato Observatory, Wakayama, Japan
// License: GPL (General Public License)
//

// NOTE: The function is assigned inside the guard, not declared,
// because Stellarium 25.x (QJSEngine) does not expose a function
// declared inside a block outside that block.
if (typeof moveZoomToSelected === 'undefined') {

  moveZoomToSelected = function( fov )
  {

    core.setTimeRate(0.0);

    if ( 179 < StelMovementMgr.getCurrentFov() ) {
      core.moveToSelectedObject(0.5);
      StelMovementMgr.zoomTo(fov,4.0);
    } else {
      core.moveToSelectedObject(0.0);
      StelMovementMgr.zoomTo(fov,0.5);
    }

    return 0;

  };

}

