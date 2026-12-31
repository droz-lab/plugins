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
  "devicewidth": 372.0,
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
     "text": "vst~ 2 2 Compost @prefer VST3 @valuemode 2",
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
     "id": "ouvre",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      760,
      420,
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
     "id": "trie",
     "maxclass": "newobj",
     "text": "route 58 59 60 61 62 63 64 65",
     "patching_rect": [
      900,
      300,
      260,
      22
     ],
     "numinlets": 9,
     "numoutlets": 9,
     "outlettype": [
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "m0",
     "maxclass": "live.dial",
     "patching_rect": [
      900,
      60,
      44,
      48
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      113,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Macro 1",
       "parameter_shortname": "Macro 1",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Macro 1",
     "shownumber": 0
    }
   },
   {
    "box": {
     "id": "n0",
     "maxclass": "comment",
     "patching_rect": [
      900,
      480,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      104,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3
    }
   },
   {
    "box": {
     "id": "mt0",
     "maxclass": "newobj",
     "text": "t f f b 0",
     "patching_rect": [
      900,
      120,
      60,
      22
     ],
     "numinlets": 1,
     "numoutlets": 4,
     "outlettype": [
      "float",
      "float",
      "bang",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "md0",
     "maxclass": "newobj",
     "text": "delay 600",
     "patching_rect": [
      960,
      150,
      60,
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
     "id": "mu0",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      960,
      176,
      30,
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
     "id": "mg0",
     "maxclass": "newobj",
     "text": "gate 1 1",
     "patching_rect": [
      960,
      380,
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
     "id": "mx0",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      900,
      150,
      50,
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
     "id": "mp0",
     "maxclass": "newobj",
     "text": "pak 58 0.",
     "patching_rect": [
      900,
      200,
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
     "id": "mv0",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      900,
      100,
      140,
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
     "id": "ms0",
     "maxclass": "newobj",
     "text": "zl slice 1",
     "patching_rect": [
      900,
      330,
      60,
      22
     ],
     "numinlets": 2,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "mc0",
     "maxclass": "newobj",
     "text": "* 100.",
     "patching_rect": [
      900,
      356,
      50,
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
     "id": "mi0",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.4 then $f1",
     "patching_rect": [
      900,
      380,
      140,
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
     "id": "mr0",
     "maxclass": "newobj",
     "text": "t f f",
     "patching_rect": [
      900,
      406,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "mw0",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      900,
      432,
      70,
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
     "id": "ml0",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      962,
      440,
      70,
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
     "id": "m1",
     "maxclass": "live.dial",
     "patching_rect": [
      1050,
      60,
      44,
      48
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      179,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Macro 2",
       "parameter_shortname": "Macro 2",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Macro 2",
     "shownumber": 0
    }
   },
   {
    "box": {
     "id": "n1",
     "maxclass": "comment",
     "patching_rect": [
      1050,
      480,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      170,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3
    }
   },
   {
    "box": {
     "id": "mt1",
     "maxclass": "newobj",
     "text": "t f f b 0",
     "patching_rect": [
      1050,
      120,
      60,
      22
     ],
     "numinlets": 1,
     "numoutlets": 4,
     "outlettype": [
      "float",
      "float",
      "bang",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "md1",
     "maxclass": "newobj",
     "text": "delay 600",
     "patching_rect": [
      1110,
      150,
      60,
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
     "id": "mu1",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      1110,
      176,
      30,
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
     "id": "mg1",
     "maxclass": "newobj",
     "text": "gate 1 1",
     "patching_rect": [
      1110,
      380,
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
     "id": "mx1",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1050,
      150,
      50,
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
     "id": "mp1",
     "maxclass": "newobj",
     "text": "pak 59 0.",
     "patching_rect": [
      1050,
      200,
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
     "id": "mv1",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1050,
      100,
      140,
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
     "id": "ms1",
     "maxclass": "newobj",
     "text": "zl slice 1",
     "patching_rect": [
      1050,
      330,
      60,
      22
     ],
     "numinlets": 2,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "mc1",
     "maxclass": "newobj",
     "text": "* 100.",
     "patching_rect": [
      1050,
      356,
      50,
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
     "id": "mi1",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.4 then $f1",
     "patching_rect": [
      1050,
      380,
      140,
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
     "id": "mr1",
     "maxclass": "newobj",
     "text": "t f f",
     "patching_rect": [
      1050,
      406,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "mw1",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      1050,
      432,
      70,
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
     "id": "ml1",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      1112,
      440,
      70,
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
     "id": "m2",
     "maxclass": "live.dial",
     "patching_rect": [
      1200,
      60,
      44,
      48
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      245,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Macro 3",
       "parameter_shortname": "Macro 3",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Macro 3",
     "shownumber": 0
    }
   },
   {
    "box": {
     "id": "n2",
     "maxclass": "comment",
     "patching_rect": [
      1200,
      480,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      236,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3
    }
   },
   {
    "box": {
     "id": "mt2",
     "maxclass": "newobj",
     "text": "t f f b 0",
     "patching_rect": [
      1200,
      120,
      60,
      22
     ],
     "numinlets": 1,
     "numoutlets": 4,
     "outlettype": [
      "float",
      "float",
      "bang",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "md2",
     "maxclass": "newobj",
     "text": "delay 600",
     "patching_rect": [
      1260,
      150,
      60,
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
     "id": "mu2",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      1260,
      176,
      30,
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
     "id": "mg2",
     "maxclass": "newobj",
     "text": "gate 1 1",
     "patching_rect": [
      1260,
      380,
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
     "id": "mx2",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1200,
      150,
      50,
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
     "id": "mp2",
     "maxclass": "newobj",
     "text": "pak 60 0.",
     "patching_rect": [
      1200,
      200,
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
     "id": "mv2",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1200,
      100,
      140,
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
     "id": "ms2",
     "maxclass": "newobj",
     "text": "zl slice 1",
     "patching_rect": [
      1200,
      330,
      60,
      22
     ],
     "numinlets": 2,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "mc2",
     "maxclass": "newobj",
     "text": "* 100.",
     "patching_rect": [
      1200,
      356,
      50,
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
     "id": "mi2",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.4 then $f1",
     "patching_rect": [
      1200,
      380,
      140,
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
     "id": "mr2",
     "maxclass": "newobj",
     "text": "t f f",
     "patching_rect": [
      1200,
      406,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "mw2",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      1200,
      432,
      70,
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
     "id": "ml2",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      1262,
      440,
      70,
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
     "id": "m3",
     "maxclass": "live.dial",
     "patching_rect": [
      1350,
      60,
      44,
      48
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      311,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Macro 4",
       "parameter_shortname": "Macro 4",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Macro 4",
     "shownumber": 0
    }
   },
   {
    "box": {
     "id": "n3",
     "maxclass": "comment",
     "patching_rect": [
      1350,
      480,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      302,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3
    }
   },
   {
    "box": {
     "id": "mt3",
     "maxclass": "newobj",
     "text": "t f f b 0",
     "patching_rect": [
      1350,
      120,
      60,
      22
     ],
     "numinlets": 1,
     "numoutlets": 4,
     "outlettype": [
      "float",
      "float",
      "bang",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "md3",
     "maxclass": "newobj",
     "text": "delay 600",
     "patching_rect": [
      1410,
      150,
      60,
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
     "id": "mu3",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      1410,
      176,
      30,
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
     "id": "mg3",
     "maxclass": "newobj",
     "text": "gate 1 1",
     "patching_rect": [
      1410,
      380,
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
     "id": "mx3",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1350,
      150,
      50,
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
     "id": "mp3",
     "maxclass": "newobj",
     "text": "pak 61 0.",
     "patching_rect": [
      1350,
      200,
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
     "id": "mv3",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1350,
      100,
      140,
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
     "id": "ms3",
     "maxclass": "newobj",
     "text": "zl slice 1",
     "patching_rect": [
      1350,
      330,
      60,
      22
     ],
     "numinlets": 2,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "mc3",
     "maxclass": "newobj",
     "text": "* 100.",
     "patching_rect": [
      1350,
      356,
      50,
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
     "id": "mi3",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.4 then $f1",
     "patching_rect": [
      1350,
      380,
      140,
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
     "id": "mr3",
     "maxclass": "newobj",
     "text": "t f f",
     "patching_rect": [
      1350,
      406,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "mw3",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      1350,
      432,
      70,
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
     "id": "ml3",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      1412,
      440,
      70,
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
     "id": "m4",
     "maxclass": "live.dial",
     "patching_rect": [
      1500,
      60,
      44,
      48
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      113,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Macro 5",
       "parameter_shortname": "Macro 5",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Macro 5",
     "shownumber": 0
    }
   },
   {
    "box": {
     "id": "n4",
     "maxclass": "comment",
     "patching_rect": [
      1500,
      480,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      104,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3
    }
   },
   {
    "box": {
     "id": "mt4",
     "maxclass": "newobj",
     "text": "t f f b 0",
     "patching_rect": [
      1500,
      120,
      60,
      22
     ],
     "numinlets": 1,
     "numoutlets": 4,
     "outlettype": [
      "float",
      "float",
      "bang",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "md4",
     "maxclass": "newobj",
     "text": "delay 600",
     "patching_rect": [
      1560,
      150,
      60,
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
     "id": "mu4",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      1560,
      176,
      30,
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
     "id": "mg4",
     "maxclass": "newobj",
     "text": "gate 1 1",
     "patching_rect": [
      1560,
      380,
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
     "id": "mx4",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1500,
      150,
      50,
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
     "id": "mp4",
     "maxclass": "newobj",
     "text": "pak 62 0.",
     "patching_rect": [
      1500,
      200,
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
     "id": "mv4",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1500,
      100,
      140,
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
     "id": "ms4",
     "maxclass": "newobj",
     "text": "zl slice 1",
     "patching_rect": [
      1500,
      330,
      60,
      22
     ],
     "numinlets": 2,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "mc4",
     "maxclass": "newobj",
     "text": "* 100.",
     "patching_rect": [
      1500,
      356,
      50,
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
     "id": "mi4",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.4 then $f1",
     "patching_rect": [
      1500,
      380,
      140,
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
     "id": "mr4",
     "maxclass": "newobj",
     "text": "t f f",
     "patching_rect": [
      1500,
      406,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "mw4",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      1500,
      432,
      70,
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
     "id": "ml4",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      1562,
      440,
      70,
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
     "id": "m5",
     "maxclass": "live.dial",
     "patching_rect": [
      1650,
      60,
      44,
      48
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      179,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Macro 6",
       "parameter_shortname": "Macro 6",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Macro 6",
     "shownumber": 0
    }
   },
   {
    "box": {
     "id": "n5",
     "maxclass": "comment",
     "patching_rect": [
      1650,
      480,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      170,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3
    }
   },
   {
    "box": {
     "id": "mt5",
     "maxclass": "newobj",
     "text": "t f f b 0",
     "patching_rect": [
      1650,
      120,
      60,
      22
     ],
     "numinlets": 1,
     "numoutlets": 4,
     "outlettype": [
      "float",
      "float",
      "bang",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "md5",
     "maxclass": "newobj",
     "text": "delay 600",
     "patching_rect": [
      1710,
      150,
      60,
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
     "id": "mu5",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      1710,
      176,
      30,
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
     "id": "mg5",
     "maxclass": "newobj",
     "text": "gate 1 1",
     "patching_rect": [
      1710,
      380,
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
     "id": "mx5",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1650,
      150,
      50,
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
     "id": "mp5",
     "maxclass": "newobj",
     "text": "pak 63 0.",
     "patching_rect": [
      1650,
      200,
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
     "id": "mv5",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1650,
      100,
      140,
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
     "id": "ms5",
     "maxclass": "newobj",
     "text": "zl slice 1",
     "patching_rect": [
      1650,
      330,
      60,
      22
     ],
     "numinlets": 2,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "mc5",
     "maxclass": "newobj",
     "text": "* 100.",
     "patching_rect": [
      1650,
      356,
      50,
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
     "id": "mi5",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.4 then $f1",
     "patching_rect": [
      1650,
      380,
      140,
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
     "id": "mr5",
     "maxclass": "newobj",
     "text": "t f f",
     "patching_rect": [
      1650,
      406,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "mw5",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      1650,
      432,
      70,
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
     "id": "ml5",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      1712,
      440,
      70,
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
     "id": "m6",
     "maxclass": "live.dial",
     "patching_rect": [
      1800,
      60,
      44,
      48
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      245,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Macro 7",
       "parameter_shortname": "Macro 7",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Macro 7",
     "shownumber": 0
    }
   },
   {
    "box": {
     "id": "n6",
     "maxclass": "comment",
     "patching_rect": [
      1800,
      480,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      236,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3
    }
   },
   {
    "box": {
     "id": "mt6",
     "maxclass": "newobj",
     "text": "t f f b 0",
     "patching_rect": [
      1800,
      120,
      60,
      22
     ],
     "numinlets": 1,
     "numoutlets": 4,
     "outlettype": [
      "float",
      "float",
      "bang",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "md6",
     "maxclass": "newobj",
     "text": "delay 600",
     "patching_rect": [
      1860,
      150,
      60,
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
     "id": "mu6",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      1860,
      176,
      30,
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
     "id": "mg6",
     "maxclass": "newobj",
     "text": "gate 1 1",
     "patching_rect": [
      1860,
      380,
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
     "id": "mx6",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1800,
      150,
      50,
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
     "id": "mp6",
     "maxclass": "newobj",
     "text": "pak 64 0.",
     "patching_rect": [
      1800,
      200,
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
     "id": "mv6",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1800,
      100,
      140,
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
     "id": "ms6",
     "maxclass": "newobj",
     "text": "zl slice 1",
     "patching_rect": [
      1800,
      330,
      60,
      22
     ],
     "numinlets": 2,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "mc6",
     "maxclass": "newobj",
     "text": "* 100.",
     "patching_rect": [
      1800,
      356,
      50,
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
     "id": "mi6",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.4 then $f1",
     "patching_rect": [
      1800,
      380,
      140,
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
     "id": "mr6",
     "maxclass": "newobj",
     "text": "t f f",
     "patching_rect": [
      1800,
      406,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "mw6",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      1800,
      432,
      70,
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
     "id": "ml6",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      1862,
      440,
      70,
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
     "id": "m7",
     "maxclass": "live.dial",
     "patching_rect": [
      1950,
      60,
      44,
      48
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      311,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Macro 8",
       "parameter_shortname": "Macro 8",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Macro 8",
     "shownumber": 0
    }
   },
   {
    "box": {
     "id": "n7",
     "maxclass": "comment",
     "patching_rect": [
      1950,
      480,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      302,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3
    }
   },
   {
    "box": {
     "id": "mt7",
     "maxclass": "newobj",
     "text": "t f f b 0",
     "patching_rect": [
      1950,
      120,
      60,
      22
     ],
     "numinlets": 1,
     "numoutlets": 4,
     "outlettype": [
      "float",
      "float",
      "bang",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "md7",
     "maxclass": "newobj",
     "text": "delay 600",
     "patching_rect": [
      2010,
      150,
      60,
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
     "id": "mu7",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      2010,
      176,
      30,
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
     "id": "mg7",
     "maxclass": "newobj",
     "text": "gate 1 1",
     "patching_rect": [
      2010,
      380,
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
     "id": "mx7",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1950,
      150,
      50,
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
     "id": "mp7",
     "maxclass": "newobj",
     "text": "pak 65 0.",
     "patching_rect": [
      1950,
      200,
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
     "id": "mv7",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1950,
      100,
      140,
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
     "id": "ms7",
     "maxclass": "newobj",
     "text": "zl slice 1",
     "patching_rect": [
      1950,
      330,
      60,
      22
     ],
     "numinlets": 2,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "mc7",
     "maxclass": "newobj",
     "text": "* 100.",
     "patching_rect": [
      1950,
      356,
      50,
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
     "id": "mi7",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.4 then $f1",
     "patching_rect": [
      1950,
      380,
      140,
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
     "id": "mr7",
     "maxclass": "newobj",
     "text": "t f f",
     "patching_rect": [
      1950,
      406,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "mw7",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      1950,
      432,
      70,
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
     "id": "ml7",
     "maxclass": "newobj",
     "text": "prepend set",
     "patching_rect": [
      2012,
      440,
      70,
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
     "id": "attente2",
     "maxclass": "newobj",
     "text": "delay 500",
     "patching_rect": [
      760,
      170,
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
     "id": "apres2",
     "maxclass": "newobj",
     "text": "deferlow",
     "patching_rect": [
      760,
      196,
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
     "id": "tbb3",
     "maxclass": "newobj",
     "text": "t b b b",
     "patching_rect": [
      760,
      222,
      60,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "bang",
      "bang",
      "bang"
     ]
    }
   },
   {
    "box": {
     "id": "jamais",
     "maxclass": "message",
     "text": "-1000.",
     "patching_rect": [
      840,
      250,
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
     "id": "un",
     "maxclass": "message",
     "text": "1",
     "patching_rect": [
      800,
      250,
      30,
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
     "id": "marche",
     "maxclass": "message",
     "text": "1",
     "patching_rect": [
      760,
      250,
      30,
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
     "id": "horloge",
     "maxclass": "newobj",
     "text": "metro 500",
     "patching_rect": [
      760,
      280,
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
     "id": "releve",
     "maxclass": "message",
     "text": "get 58, get 59, get 60, get 61, get 62, get 63, get 64, get 65",
     "patching_rect": [
      760,
      310,
      120,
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
      "ouvre",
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
      "vst",
      3
     ],
     "destination": [
      "trie",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m0",
      0
     ],
     "destination": [
      "mv0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mv0",
      0
     ],
     "destination": [
      "mt0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt0",
      1
     ],
     "destination": [
      "mv0",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt0",
      3
     ],
     "destination": [
      "mg0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt0",
      2
     ],
     "destination": [
      "md0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "md0",
      0
     ],
     "destination": [
      "mu0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mu0",
      0
     ],
     "destination": [
      "mg0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt0",
      1
     ],
     "destination": [
      "mi0",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt0",
      0
     ],
     "destination": [
      "mx0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mx0",
      0
     ],
     "destination": [
      "mp0",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mp0",
      0
     ],
     "destination": [
      "ouvre",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "trie",
      0
     ],
     "destination": [
      "ms0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms0",
      1
     ],
     "destination": [
      "ml0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ml0",
      0
     ],
     "destination": [
      "n0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms0",
      0
     ],
     "destination": [
      "mc0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mc0",
      0
     ],
     "destination": [
      "mg0",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mg0",
      0
     ],
     "destination": [
      "mi0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mi0",
      0
     ],
     "destination": [
      "mr0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr0",
      1
     ],
     "destination": [
      "mi0",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr0",
      1
     ],
     "destination": [
      "mv0",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr0",
      0
     ],
     "destination": [
      "mw0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mw0",
      0
     ],
     "destination": [
      "m0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m1",
      0
     ],
     "destination": [
      "mv1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mv1",
      0
     ],
     "destination": [
      "mt1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt1",
      1
     ],
     "destination": [
      "mv1",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt1",
      3
     ],
     "destination": [
      "mg1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt1",
      2
     ],
     "destination": [
      "md1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "md1",
      0
     ],
     "destination": [
      "mu1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mu1",
      0
     ],
     "destination": [
      "mg1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt1",
      1
     ],
     "destination": [
      "mi1",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt1",
      0
     ],
     "destination": [
      "mx1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mx1",
      0
     ],
     "destination": [
      "mp1",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mp1",
      0
     ],
     "destination": [
      "ouvre",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "trie",
      1
     ],
     "destination": [
      "ms1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms1",
      1
     ],
     "destination": [
      "ml1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ml1",
      0
     ],
     "destination": [
      "n1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms1",
      0
     ],
     "destination": [
      "mc1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mc1",
      0
     ],
     "destination": [
      "mg1",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mg1",
      0
     ],
     "destination": [
      "mi1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mi1",
      0
     ],
     "destination": [
      "mr1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr1",
      1
     ],
     "destination": [
      "mi1",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr1",
      1
     ],
     "destination": [
      "mv1",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr1",
      0
     ],
     "destination": [
      "mw1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mw1",
      0
     ],
     "destination": [
      "m1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m2",
      0
     ],
     "destination": [
      "mv2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mv2",
      0
     ],
     "destination": [
      "mt2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt2",
      1
     ],
     "destination": [
      "mv2",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt2",
      3
     ],
     "destination": [
      "mg2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt2",
      2
     ],
     "destination": [
      "md2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "md2",
      0
     ],
     "destination": [
      "mu2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mu2",
      0
     ],
     "destination": [
      "mg2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt2",
      1
     ],
     "destination": [
      "mi2",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt2",
      0
     ],
     "destination": [
      "mx2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mx2",
      0
     ],
     "destination": [
      "mp2",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mp2",
      0
     ],
     "destination": [
      "ouvre",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "trie",
      2
     ],
     "destination": [
      "ms2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms2",
      1
     ],
     "destination": [
      "ml2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ml2",
      0
     ],
     "destination": [
      "n2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms2",
      0
     ],
     "destination": [
      "mc2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mc2",
      0
     ],
     "destination": [
      "mg2",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mg2",
      0
     ],
     "destination": [
      "mi2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mi2",
      0
     ],
     "destination": [
      "mr2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr2",
      1
     ],
     "destination": [
      "mi2",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr2",
      1
     ],
     "destination": [
      "mv2",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr2",
      0
     ],
     "destination": [
      "mw2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mw2",
      0
     ],
     "destination": [
      "m2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m3",
      0
     ],
     "destination": [
      "mv3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mv3",
      0
     ],
     "destination": [
      "mt3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt3",
      1
     ],
     "destination": [
      "mv3",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt3",
      3
     ],
     "destination": [
      "mg3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt3",
      2
     ],
     "destination": [
      "md3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "md3",
      0
     ],
     "destination": [
      "mu3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mu3",
      0
     ],
     "destination": [
      "mg3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt3",
      1
     ],
     "destination": [
      "mi3",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt3",
      0
     ],
     "destination": [
      "mx3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mx3",
      0
     ],
     "destination": [
      "mp3",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mp3",
      0
     ],
     "destination": [
      "ouvre",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "trie",
      3
     ],
     "destination": [
      "ms3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms3",
      1
     ],
     "destination": [
      "ml3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ml3",
      0
     ],
     "destination": [
      "n3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms3",
      0
     ],
     "destination": [
      "mc3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mc3",
      0
     ],
     "destination": [
      "mg3",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mg3",
      0
     ],
     "destination": [
      "mi3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mi3",
      0
     ],
     "destination": [
      "mr3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr3",
      1
     ],
     "destination": [
      "mi3",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr3",
      1
     ],
     "destination": [
      "mv3",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr3",
      0
     ],
     "destination": [
      "mw3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mw3",
      0
     ],
     "destination": [
      "m3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m4",
      0
     ],
     "destination": [
      "mv4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mv4",
      0
     ],
     "destination": [
      "mt4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt4",
      1
     ],
     "destination": [
      "mv4",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt4",
      3
     ],
     "destination": [
      "mg4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt4",
      2
     ],
     "destination": [
      "md4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "md4",
      0
     ],
     "destination": [
      "mu4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mu4",
      0
     ],
     "destination": [
      "mg4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt4",
      1
     ],
     "destination": [
      "mi4",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt4",
      0
     ],
     "destination": [
      "mx4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mx4",
      0
     ],
     "destination": [
      "mp4",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mp4",
      0
     ],
     "destination": [
      "ouvre",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "trie",
      4
     ],
     "destination": [
      "ms4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms4",
      1
     ],
     "destination": [
      "ml4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ml4",
      0
     ],
     "destination": [
      "n4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms4",
      0
     ],
     "destination": [
      "mc4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mc4",
      0
     ],
     "destination": [
      "mg4",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mg4",
      0
     ],
     "destination": [
      "mi4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mi4",
      0
     ],
     "destination": [
      "mr4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr4",
      1
     ],
     "destination": [
      "mi4",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr4",
      1
     ],
     "destination": [
      "mv4",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr4",
      0
     ],
     "destination": [
      "mw4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mw4",
      0
     ],
     "destination": [
      "m4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m5",
      0
     ],
     "destination": [
      "mv5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mv5",
      0
     ],
     "destination": [
      "mt5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt5",
      1
     ],
     "destination": [
      "mv5",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt5",
      3
     ],
     "destination": [
      "mg5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt5",
      2
     ],
     "destination": [
      "md5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "md5",
      0
     ],
     "destination": [
      "mu5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mu5",
      0
     ],
     "destination": [
      "mg5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt5",
      1
     ],
     "destination": [
      "mi5",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt5",
      0
     ],
     "destination": [
      "mx5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mx5",
      0
     ],
     "destination": [
      "mp5",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mp5",
      0
     ],
     "destination": [
      "ouvre",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "trie",
      5
     ],
     "destination": [
      "ms5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms5",
      1
     ],
     "destination": [
      "ml5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ml5",
      0
     ],
     "destination": [
      "n5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms5",
      0
     ],
     "destination": [
      "mc5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mc5",
      0
     ],
     "destination": [
      "mg5",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mg5",
      0
     ],
     "destination": [
      "mi5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mi5",
      0
     ],
     "destination": [
      "mr5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr5",
      1
     ],
     "destination": [
      "mi5",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr5",
      1
     ],
     "destination": [
      "mv5",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr5",
      0
     ],
     "destination": [
      "mw5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mw5",
      0
     ],
     "destination": [
      "m5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m6",
      0
     ],
     "destination": [
      "mv6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mv6",
      0
     ],
     "destination": [
      "mt6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt6",
      1
     ],
     "destination": [
      "mv6",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt6",
      3
     ],
     "destination": [
      "mg6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt6",
      2
     ],
     "destination": [
      "md6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "md6",
      0
     ],
     "destination": [
      "mu6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mu6",
      0
     ],
     "destination": [
      "mg6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt6",
      1
     ],
     "destination": [
      "mi6",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt6",
      0
     ],
     "destination": [
      "mx6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mx6",
      0
     ],
     "destination": [
      "mp6",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mp6",
      0
     ],
     "destination": [
      "ouvre",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "trie",
      6
     ],
     "destination": [
      "ms6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms6",
      1
     ],
     "destination": [
      "ml6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ml6",
      0
     ],
     "destination": [
      "n6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms6",
      0
     ],
     "destination": [
      "mc6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mc6",
      0
     ],
     "destination": [
      "mg6",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mg6",
      0
     ],
     "destination": [
      "mi6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mi6",
      0
     ],
     "destination": [
      "mr6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr6",
      1
     ],
     "destination": [
      "mi6",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr6",
      1
     ],
     "destination": [
      "mv6",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr6",
      0
     ],
     "destination": [
      "mw6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mw6",
      0
     ],
     "destination": [
      "m6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m7",
      0
     ],
     "destination": [
      "mv7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mv7",
      0
     ],
     "destination": [
      "mt7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt7",
      1
     ],
     "destination": [
      "mv7",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt7",
      3
     ],
     "destination": [
      "mg7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt7",
      2
     ],
     "destination": [
      "md7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "md7",
      0
     ],
     "destination": [
      "mu7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mu7",
      0
     ],
     "destination": [
      "mg7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt7",
      1
     ],
     "destination": [
      "mi7",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt7",
      0
     ],
     "destination": [
      "mx7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mx7",
      0
     ],
     "destination": [
      "mp7",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mp7",
      0
     ],
     "destination": [
      "ouvre",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "trie",
      7
     ],
     "destination": [
      "ms7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms7",
      1
     ],
     "destination": [
      "ml7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ml7",
      0
     ],
     "destination": [
      "n7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ms7",
      0
     ],
     "destination": [
      "mc7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mc7",
      0
     ],
     "destination": [
      "mg7",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mg7",
      0
     ],
     "destination": [
      "mi7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mi7",
      0
     ],
     "destination": [
      "mr7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr7",
      1
     ],
     "destination": [
      "mi7",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr7",
      1
     ],
     "destination": [
      "mv7",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mr7",
      0
     ],
     "destination": [
      "mw7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mw7",
      0
     ],
     "destination": [
      "m7",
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
      "attente2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "attente2",
      0
     ],
     "destination": [
      "apres2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "apres2",
      0
     ],
     "destination": [
      "tbb3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tbb3",
      2
     ],
     "destination": [
      "jamais",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "jamais",
      0
     ],
     "destination": [
      "mi0",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "jamais",
      0
     ],
     "destination": [
      "mi1",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "jamais",
      0
     ],
     "destination": [
      "mi2",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "jamais",
      0
     ],
     "destination": [
      "mi3",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "jamais",
      0
     ],
     "destination": [
      "mi4",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "jamais",
      0
     ],
     "destination": [
      "mi5",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "jamais",
      0
     ],
     "destination": [
      "mi6",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "jamais",
      0
     ],
     "destination": [
      "mi7",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tbb3",
      1
     ],
     "destination": [
      "marche",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "marche",
      0
     ],
     "destination": [
      "horloge",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "horloge",
      0
     ],
     "destination": [
      "releve",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "releve",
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
      "tbb3",
      0
     ],
     "destination": [
      "un",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "un",
      0
     ],
     "destination": [
      "ouvre",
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