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
   640,
   480
  ],
  "openinpresentation": 1,
  "devicewidth": 100.0,
  "boxes": [
   {
    "box": {
     "id": "in",
     "maxclass": "newobj",
     "text": "midiin",
     "patching_rect": [
      20,
      20,
      60,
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
      420,
      60,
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
      260,
      260,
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
     "id": "titre",
     "maxclass": "comment",
     "patching_rect": [
      200,
      20,
      120,
      20
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      4,
      2,
      120,
      18
     ],
     "text": "COMPOST",
     "fontsize": 11.0,
     "fontface": 1
    }
   },
   {
    "box": {
     "id": "mode",
     "maxclass": "live.menu",
     "patching_rect": [
      200,
      60,
      100,
      15
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "",
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      4,
      34,
      90,
      15
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Mode",
       "parameter_shortname": "Mode",
       "parameter_type": 2,
       "parameter_enum": [
        "Chef",
        "Pupitre"
       ],
       "parameter_mmax": 1
      }
     },
     "varname": "Mode"
    }
   },
   {
    "box": {
     "id": "role",
     "maxclass": "live.menu",
     "patching_rect": [
      320,
      60,
      100,
      15
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "",
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      4,
      70,
      90,
      15
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Role",
       "parameter_shortname": "Role",
       "parameter_type": 2,
       "parameter_enum": [
        "Basse",
        "Accords",
        "Arpege",
        "Melodie",
        "Batterie",
        "Nappe",
        "Contrechant",
        "FX"
       ],
       "parameter_mmax": 7
      }
     },
     "varname": "Role"
    }
   },
   {
    "box": {
     "id": "lm",
     "maxclass": "comment",
     "patching_rect": [
      200,
      40,
      60,
      20
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      4,
      20,
      60,
      14
     ],
     "text": "Mode",
     "fontsize": 9.0
    }
   },
   {
    "box": {
     "id": "lr",
     "maxclass": "comment",
     "patching_rect": [
      320,
      40,
      60,
      20
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      4,
      56,
      60,
      14
     ],
     "text": "Role",
     "fontsize": 9.0
    }
   },
   {
    "box": {
     "id": "ouvrir",
     "maxclass": "live.text",
     "patching_rect": [
      440,
      60,
      80,
      20
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      4,
      100,
      90,
      18
     ],
     "text": "Ouvrir",
     "texton": "Ouvrir",
     "mode": 0,
     "parameter_enable": 0
    }
   },
   {
    "box": {
     "id": "pm",
     "maxclass": "newobj",
     "text": "pak 1 0.",
     "patching_rect": [
      200,
      120,
      60,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "div",
     "maxclass": "newobj",
     "text": "/ 3.",
     "patching_rect": [
      320,
      132,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "pr",
     "maxclass": "newobj",
     "text": "pak 33 0.",
     "patching_rect": [
      320,
      160,
      60,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "tii",
     "maxclass": "newobj",
     "text": "t i i i i i",
     "patching_rect": [
      320,
      76,
      70,
      22
     ],
     "numinlets": 1,
     "numoutlets": 5,
     "outlettype": [
      "int",
      "int",
      "int",
      "int",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "estbat",
     "maxclass": "newobj",
     "text": "== 4",
     "patching_rect": [
      400,
      90,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "chg",
     "maxclass": "newobj",
     "text": "change",
     "patching_rect": [
      400,
      104,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "",
      "int",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "pb",
     "maxclass": "newobj",
     "text": "pak 48 0.",
     "patching_rect": [
      400,
      132,
      60,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "split",
     "maxclass": "newobj",
     "text": "split 0 3",
     "patching_rect": [
      320,
      104,
      60,
      22
     ],
     "numinlets": 3,
     "numoutlets": 2,
     "outlettype": [
      "int",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "estnap",
     "maxclass": "newobj",
     "text": "== 5",
     "patching_rect": [
      480,
      90,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "chgn",
     "maxclass": "newobj",
     "text": "change",
     "patching_rect": [
      480,
      104,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "",
      "int",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "pn",
     "maxclass": "newobj",
     "text": "pak 100 0.",
     "patching_rect": [
      480,
      132,
      66,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "estcon",
     "maxclass": "newobj",
     "text": "== 6",
     "patching_rect": [
      560,
      90,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "chgc",
     "maxclass": "newobj",
     "text": "change",
     "patching_rect": [
      560,
      104,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "",
      "int",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "pc",
     "maxclass": "newobj",
     "text": "pak 106 0.",
     "patching_rect": [
      560,
      132,
      66,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "estfx",
     "maxclass": "newobj",
     "text": "== 7",
     "patching_rect": [
      640,
      90,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "chgf",
     "maxclass": "newobj",
     "text": "change",
     "patching_rect": [
      640,
      104,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "",
      "int",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "pf",
     "maxclass": "newobj",
     "text": "pak 113 0.",
     "patching_rect": [
      640,
      132,
      66,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "init",
     "maxclass": "newobj",
     "text": "live.thisdevice",
     "patching_rect": [
      600,
      20,
      90,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "bang",
      "int",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "tbb",
     "maxclass": "newobj",
     "text": "t b b",
     "patching_rect": [
      600,
      50,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "bang"
     ]
    }
   },
   {
    "box": {
     "id": "attente",
     "maxclass": "newobj",
     "text": "delay 1000",
     "patching_rect": [
      720,
      50,
      70,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "bang"
     ]
    }
   },
   {
    "box": {
     "id": "apres",
     "maxclass": "newobj",
     "text": "deferlow",
     "patching_rect": [
      720,
      78,
      60,
      22
     ],
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "tbb2",
     "maxclass": "newobj",
     "text": "t b b",
     "patching_rect": [
      720,
      106,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "bang"
     ]
    }
   },
   {
    "box": {
     "id": "vider",
     "maxclass": "message",
     "text": "set -1",
     "patching_rect": [
      740,
      134,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "msgopen",
     "maxclass": "newobj",
     "text": "t open",
     "patching_rect": [
      440,
      120,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ]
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
      "mode",
      0
     ],
     "destination": [
      "pm",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "role",
      0
     ],
     "destination": [
      "tii",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tii",
      4
     ],
     "destination": [
      "estfx",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "estfx",
      0
     ],
     "destination": [
      "chgf",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "chgf",
      0
     ],
     "destination": [
      "pf",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "pf",
      0
     ],
     "destination": [
      "vst",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tii",
      3
     ],
     "destination": [
      "estcon",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "estcon",
      0
     ],
     "destination": [
      "chgc",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "chgc",
      0
     ],
     "destination": [
      "pc",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "pc",
      0
     ],
     "destination": [
      "vst",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tii",
      2
     ],
     "destination": [
      "estnap",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "estnap",
      0
     ],
     "destination": [
      "chgn",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "chgn",
      0
     ],
     "destination": [
      "pn",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "pn",
      0
     ],
     "destination": [
      "vst",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tii",
      1
     ],
     "destination": [
      "estbat",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "estbat",
      0
     ],
     "destination": [
      "chg",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "chg",
      0
     ],
     "destination": [
      "pb",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "pb",
      0
     ],
     "destination": [
      "vst",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tii",
      0
     ],
     "destination": [
      "split",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "split",
      0
     ],
     "destination": [
      "div",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "div",
      0
     ],
     "destination": [
      "pr",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "pm",
      0
     ],
     "destination": [
      "vst",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "pr",
      0
     ],
     "destination": [
      "vst",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "init",
      0
     ],
     "destination": [
      "tbb",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tbb",
      0
     ],
     "destination": [
      "role",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tbb",
      1
     ],
     "destination": [
      "mode",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "init",
      0
     ],
     "destination": [
      "attente",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "attente",
      0
     ],
     "destination": [
      "apres",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "apres",
      0
     ],
     "destination": [
      "tbb2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tbb2",
      1
     ],
     "destination": [
      "vider",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "vider",
      0
     ],
     "destination": [
      "chg",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "vider",
      0
     ],
     "destination": [
      "chgn",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "vider",
      0
     ],
     "destination": [
      "chgc",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "vider",
      0
     ],
     "destination": [
      "chgf",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tbb2",
      0
     ],
     "destination": [
      "role",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ouvrir",
      0
     ],
     "destination": [
      "msgopen",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "msgopen",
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