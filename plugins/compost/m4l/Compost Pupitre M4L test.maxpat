{
 "patcher": {
  "fileversion": 1,
  "appversion": {
   "major": 9,
   "minor": 0,
   "revision": 0,
   "architecture": "x64",
   "modernui": 1
  },
  "classnamespace": "box",
  "rect": [
   100,
   100,
   700,
   400
  ],
  "openinpresentation": 0,
  "boxes": [
   {
    "box": {
     "id": "in",
     "maxclass": "newobj",
     "text": "midiin",
     "patching_rect": [
      20,
      20,
      200,
      22
     ],
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "out",
     "maxclass": "newobj",
     "text": "midiout",
     "patching_rect": [
      20,
      300,
      200,
      22
     ],
     "numinlets": 1,
     "numoutlets": 0
    }
   },
   {
    "box": {
     "id": "vst",
     "maxclass": "newobj",
     "text": "vst~ 2 2 Compost @prefer VST3",
     "patching_rect": [
      200,
      80,
      200,
      22
     ],
     "numinlets": 2,
     "numoutlets": 8,
     "outlettype": [
      "signal",
      "signal",
      "",
      "",
      "int",
      "",
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "p2",
     "maxclass": "newobj",
     "text": "print vst_out2",
     "patching_rect": [
      320,
      200,
      200,
      22
     ],
     "numinlets": 1,
     "numoutlets": 0
    }
   },
   {
    "box": {
     "id": "p3",
     "maxclass": "newobj",
     "text": "print vst_out3",
     "patching_rect": [
      380,
      200,
      200,
      22
     ],
     "numinlets": 1,
     "numoutlets": 0
    }
   },
   {
    "box": {
     "id": "p5",
     "maxclass": "newobj",
     "text": "print vst_out5",
     "patching_rect": [
      500,
      200,
      200,
      22
     ],
     "numinlets": 1,
     "numoutlets": 0
    }
   },
   {
    "box": {
     "id": "p6",
     "maxclass": "newobj",
     "text": "print vst_out6",
     "patching_rect": [
      560,
      200,
      200,
      22
     ],
     "numinlets": 1,
     "numoutlets": 0
    }
   },
   {
    "box": {
     "id": "p7",
     "maxclass": "newobj",
     "text": "print vst_out7",
     "patching_rect": [
      620,
      200,
      200,
      22
     ],
     "numinlets": 1,
     "numoutlets": 0
    }
   },
   {
    "box": {
     "id": "pm",
     "maxclass": "newobj",
     "text": "print compost_midi",
     "patching_rect": [
      200,
      240,
      200,
      22
     ],
     "numinlets": 1,
     "numoutlets": 0
    }
   },
   {
    "box": {
     "id": "ed",
     "maxclass": "message",
     "text": "open",
     "patching_rect": [
      420,
      20,
      200,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1
    }
   }
  ],
  "lines": [
   {
    "patchline": {
     "source": [
      "in",
      0
     ],
     "destination": [
      "out",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "vst",
      2
     ],
     "destination": [
      "p2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "vst",
      3
     ],
     "destination": [
      "p3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "vst",
      5
     ],
     "destination": [
      "p5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "vst",
      6
     ],
     "destination": [
      "p6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "vst",
      7
     ],
     "destination": [
      "p7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "vst",
      4
     ],
     "destination": [
      "pm",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "vst",
      4
     ],
     "destination": [
      "out",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ed",
      0
     ],
     "destination": [
      "vst",
      0
     ]
    }
   }
  ]
 }
}