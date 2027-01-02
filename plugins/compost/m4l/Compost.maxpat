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
     ],
     "varname": "cedevice"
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
   },
   {
    "box": {
     "id": "conf",
     "maxclass": "live.text",
     "patching_rect": [
      440,
      180,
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
      122,
      90,
      18
     ],
     "text": "Configurer",
     "texton": "Configurer",
     "mode": 1,
     "parameter_enable": 0,
     "varname": "Configurer"
    }
   },
   {
    "box": {
     "id": "btempo",
     "maxclass": "live.text",
     "patching_rect": [
      480,
      210,
      50,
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
      146,
      44,
      16
     ],
     "text": "Tempo",
     "texton": "Tempo",
     "mode": 1,
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Tempo du preset",
       "parameter_shortname": "Tempo",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_initial_enable": 1,
       "parameter_initial": [
        1
       ]
      }
     },
     "varname": "TempoDuPreset"
    }
   },
   {
    "box": {
     "id": "bgamme",
     "maxclass": "live.text",
     "patching_rect": [
      940,
      210,
      50,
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
      50,
      146,
      44,
      16
     ],
     "text": "Gamme",
     "texton": "Gamme",
     "mode": 1,
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Gamme du preset",
       "parameter_shortname": "Gamme",
       "parameter_type": 2,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_mmax": 1,
       "parameter_initial_enable": 1,
       "parameter_initial": [
        1
       ]
      }
     },
     "varname": "GammeDuPreset"
    }
   },
   {
    "box": {
     "id": "cases",
     "maxclass": "v8.codebox",
     "code": "// Compost.amxd, objet v8.codebox \u00ab cases \u00bb (build.py copie ce fichier dans le device).\n// Deux choses, demandees par Fx le 02/01/2027 :\n//  1. \u00ab Configurer \u00bb : ouvre la fenetre de Compost ; chaque reglage qu'on y touche prend un des 32 potards \u00ab Reglage n \u00bb du\n//     device, donc se mappe et s'automatise dans Live. Le plugin tient la table (src/CasesLive.h), ce script la montre.\n//  2. Un preset pose dans la fenetre regle le tempo et la gamme du Set (boutons \u00ab Tempo \u00bb et \u00ab Gamme \u00bb).\n// Le trajet potard vers plugin reste en objets Max (pas ici) : ce script tourne sur le fil lent, l'automation n'y passe pas.\ninlets = 1;\noutlets = 1; // vers vst~\n\nvar NB = 32;\nvar CONFIGURER = 122, CASE1 = 123, PRESET = 155; // rangs vst~, poses par build.py\nvar LARGEUR = 372, PAS = 66;                  // largeur du device sans case, et d'une colonne\nvar TENUE = 600;                           // ms : apres un geste sur un potard, le retour du plugin attend\n\nvar pret = false, actif = false, revision = -1, tour = 0;\nvar compteurPreset = -1;\nvar largeurVue = -1;\nvar cases = [];\nfor (var k = 0; k < NB; k++) cases.push({ rang: -1, nom: \"Reglage \" + (k + 1), texte: null, valeur: -1000, rendu: -1000, geste: -100000 });\nvar bascule = 0;\n\nvar patch = this.patcher;\nfunction dire(nom) {\n    var o = patch.getnamed(nom);\n    if (o) o.message.apply(o, Array.prototype.slice.call(arguments, 1));\n}\n// Un ordre au plugin. JUCE ignore une valeur egale a celle qu'il lit (0) ou a la precedente : jamais 0, et on alterne.\nfunction ordre(rang, oui) {\n    bascule = 1 - bascule;\n    outlet(0, rang, (oui ? 0.8 : 0.2) + 0.1 * bascule);\n}\nfunction maintenant() { return new Date().getTime(); }\n\n// Le Set est charge (live.thisdevice, puis une attente : vst~ a repris son etat).\nfunction demarrer() {\n    revision = -1;\n    compteurPreset = -1; // le preset deja pose n'est pas rejoue a l'ouverture du Set\n    largeurVue = -1;\n    for (var k = 0; k < NB; k++) {\n        cases[k].rang = -1; // inconnu : la premiere reponse pose tout\n        cases[k].texte = null;\n    }\n    pret = true;\n}\n\n// Toutes les 250 ms. Les cases vides ne sont relues que si la table a change.\nfunction releve() {\n    if (!pret) return;\n    tour++;\n    outlet(0, \"get\", CONFIGURER);\n    outlet(0, \"get\", PRESET);\n    if (tour % 2 === 0)\n        for (var k = 0; k < NB; k++)\n            if (cases[k].rang > 0) outlet(0, \"get\", CASE1 + k);\n}\n\n// Reponse de vst~ a \u00ab get n \u00bb : n, valeur, texte.\nfunction list() {\n    if (!pret) return;\n    var a = Array.prototype.slice.call(arguments);\n    if (a.length < 3) return;\n    var n = a[0], t = a.slice(2).join(\" \").split(\"|\");\n    if (n === CONFIGURER) {\n        if (t.length < 2) return;\n        var oui = t[0] === \"1\";\n        if (oui !== actif) {\n            actif = oui; // \u00ab Termine \u00bb ou la fenetre fermee : le bouton suit\n            dire(\"Configurer\", \"set\", actif ? 1 : 0);\n            for (var j = 0; j < NB; j++) montrer(j);\n        }\n        if (t[1] !== String(revision)) {\n            revision = t[1];\n            for (var k = 0; k < NB; k++) outlet(0, \"get\", CASE1 + k);\n        }\n    } else if (n === PRESET) {\n        if (t.length >= 4) preset(t);\n    } else if (n >= CASE1 && n < CASE1 + NB) {\n        uneCase(n - CASE1, t);\n    }\n}\n\nfunction uneCase(k, t) {\n    var c = cases[k], rang = parseInt(t[0], 10) || 0;\n    if (rang <= 0 || t.length < 4) rang = 0;\n    if (rang !== c.rang) {\n        c.rang = rang;\n        c.valeur = c.rendu = -1000;\n        c.geste = -100000;\n        dire(\"porte\" + (k + 1), \"int\", 0); // rien ne part pendant le changement\n        dire(\"rang\" + (k + 1), \"set\", rang);\n        // Le titre du potard est etroit : \u00ab Batterie : swing \u00bb s'y coupait en \u00ab Batterie... \u00bb (vu dans Live, 02/01/2027). Le nom\n        // complet reste dessous.\n        var nom = rang > 0 ? t[2].split(\" : \").pop() : \"Reglage \" + (k + 1);\n        nom = nom.charAt(0).toUpperCase() + nom.slice(1);\n        if (nom !== c.nom) {\n            c.nom = nom;\n            dire(\"Reglage \" + (k + 1), \"_parameter_shortname\", nom);\n        }\n        if (rang === 0) c.texte = null;\n        montrer(k);\n        elargir();\n    }\n    if (rang === 0) return;\n    var v = parseFloat(t[1]) * 100, texte = t[2] + \"\\n\" + t.slice(3).join(\"|\");\n    // Apres un geste ou une automation, ce que le plugin a retenu (un menu a ses crans) n'est pas repris : le potard reste ou\n    // on l'a mis. Il ne suit que ce qui change ensuite dans le plugin.\n    var tenu = maintenant() - c.geste <= TENUE, change = isFinite(v) && Math.abs(v - c.rendu) > 0.4;\n    if (isFinite(v) && (tenu || change)) c.rendu = v;\n    if (!tenu && change && Math.abs(v - c.valeur) > 0.4) {\n        c.valeur = v;\n        dire(\"garde\" + (k + 1), \"float\", v); // ce \u00ab set \u00bb ne repart pas vers le plugin\n        dire(\"Reglage \" + (k + 1), \"set\", v);\n    }\n    dire(\"porte\" + (k + 1), \"int\", 1);\n    if (texte !== c.texte) {\n        c.texte = texte;\n        dire(\"nom\" + (k + 1), \"set\", texte);\n    }\n}\n\n// Un potard bouge (geste, controleur, automation) : k, valeur.\nfunction bouge(k, v) {\n    var c = cases[k - 1];\n    if (!c) return;\n    c.geste = maintenant();\n    c.valeur = v;\n}\n\nfunction configurer(v) {\n    actif = !!v;\n    ordre(CONFIGURER, actif);\n    if (actif) outlet(0, \"open\");\n    for (var k = 0; k < NB; k++) montrer(k);\n}\n\nfunction retirer(k) {\n    if (cases[k - 1] && cases[k - 1].rang > 0) ordre(CASE1 + k - 1, true);\n}\n\n// Un potard pris se voit, les autres sont caches ; sa croix, seulement pendant Configurer.\nfunction montrer(k) {\n    var la = cases[k].rang > 0;\n    dire(\"Reglage \" + (k + 1), \"hidden\", la ? 0 : 1);\n    dire(\"nom\" + (k + 1), \"hidden\", la ? 0 : 1);\n    dire(\"retirer\" + (k + 1), \"hidden\", la && actif ? 0 : 1);\n}\n\n// Le device s'elargit avec les cases prises (deux par colonne). Live n'enregistre pas cette largeur : reposee au chargement.\nfunction elargir() {\n    var derniere = -1;\n    for (var k = 0; k < NB; k++)\n        if (cases[k].rang > 0) derniere = k;\n    var l = LARGEUR + (Math.floor(derniere / 2) + 1) * PAS;\n    if (l !== largeurVue) {\n        largeurVue = l;\n        dire(\"cedevice\", \"setwidth\", l);\n    }\n}\n\nfunction allume(nom) {\n    var o = patch.getnamed(nom);\n    if (!o) return false;\n    var v = o.getvalueof();\n    return Number(Array.isArray(v) ? v[0] : v) > 0;\n}\n\n// Un preset vient d'etre pose dans la fenetre (le compteur a change ; le premier releve ne fait que le noter).\nfunction preset(t) {\n    var n = parseInt(t[0], 10);\n    if (!isFinite(n) || n === compteurPreset) return;\n    var premier = compteurPreset < 0;\n    compteurPreset = n;\n    if (premier) return;\n    var tempo = parseFloat(t[1]), tonique = parseInt(t[2], 10), gamme = t[3];\n    var veutTempo = allume(\"TempoDuPreset\") && tempo >= 20 && tempo <= 999;\n    var veutGamme = allume(\"GammeDuPreset\") && tonique >= 0 && tonique <= 11;\n    if (!veutTempo && !veutGamme) return;\n    var set = new LiveAPI(\"live_set\");\n    if (veutTempo && Math.abs(Number(set.get(\"tempo\")) - tempo) > 0.001) set.set(\"tempo\", tempo);\n    if (veutGamme && gamme) { // vide : Live n'a pas cette gamme, il garde la sienne\n        set.set(\"root_note\", tonique);\n        set.set(\"scale_name\", gamme);\n        set.set(\"scale_mode\", 1);\n    }\n}\n",
     "filename": "none",
     "fontface": 0,
     "fontname": "<Monospaced>",
     "fontsize": 12.0,
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "patching_rect": [
      20,
      700,
      600,
      400
     ],
     "saved_object_attributes": {
      "parameter_enable": 0
     }
    }
   },
   {
    "box": {
     "id": "retard",
     "maxclass": "newobj",
     "text": "deferlow",
     "patching_rect": [
      900,
      640,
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
     "id": "pconf",
     "maxclass": "newobj",
     "text": "prepend configurer",
     "patching_rect": [
      440,
      240,
      110,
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
     "id": "demarrer",
     "maxclass": "message",
     "text": "demarrer",
     "patching_rect": [
      820,
      222,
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
     "id": "horloge2",
     "maxclass": "newobj",
     "text": "metro 250",
     "patching_rect": [
      840,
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
     "id": "releve2",
     "maxclass": "message",
     "text": "releve",
     "patching_rect": [
      840,
      310,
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
     "id": "r0",
     "maxclass": "live.dial",
     "patching_rect": [
      20,
      1200,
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
      381,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 1",
       "parameter_shortname": "Reglage 1",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 1",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn0",
     "maxclass": "comment",
     "patching_rect": [
      20,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      372,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom1",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx0",
     "maxclass": "live.text",
     "patching_rect": [
      80,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      423,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer1",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg0",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      110,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde1"
    }
   },
   {
    "box": {
     "id": "rv0",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      20,
      1296,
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
     "id": "rt0",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      20,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb0",
     "maxclass": "newobj",
     "text": "prepend bouge 1",
     "patching_rect": [
      80,
      1322,
      90,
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
     "id": "rp0",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      20,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte1"
    }
   },
   {
    "box": {
     "id": "rm0",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      20,
      1374,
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
     "id": "rd0",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      20,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri0",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      20,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang1"
    }
   },
   {
    "box": {
     "id": "rk0",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      70,
      1432,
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
     "id": "rr0",
     "maxclass": "newobj",
     "text": "prepend retirer 1",
     "patching_rect": [
      110,
      1220,
      90,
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
     "id": "rz0",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      110,
      1200,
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
     "id": "r1",
     "maxclass": "live.dial",
     "patching_rect": [
      170,
      1200,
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
      381,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 2",
       "parameter_shortname": "Reglage 2",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 2",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn1",
     "maxclass": "comment",
     "patching_rect": [
      170,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      372,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom2",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx1",
     "maxclass": "live.text",
     "patching_rect": [
      230,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      423,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer2",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg1",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      260,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde2"
    }
   },
   {
    "box": {
     "id": "rv1",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      170,
      1296,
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
     "id": "rt1",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      170,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb1",
     "maxclass": "newobj",
     "text": "prepend bouge 2",
     "patching_rect": [
      230,
      1322,
      90,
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
     "id": "rp1",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      170,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte2"
    }
   },
   {
    "box": {
     "id": "rm1",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      170,
      1374,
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
     "id": "rd1",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      170,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri1",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      170,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang2"
    }
   },
   {
    "box": {
     "id": "rk1",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      220,
      1432,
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
     "id": "rr1",
     "maxclass": "newobj",
     "text": "prepend retirer 2",
     "patching_rect": [
      260,
      1220,
      90,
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
     "id": "rz1",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      260,
      1200,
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
     "id": "r2",
     "maxclass": "live.dial",
     "patching_rect": [
      320,
      1200,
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
      447,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 3",
       "parameter_shortname": "Reglage 3",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 3",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn2",
     "maxclass": "comment",
     "patching_rect": [
      320,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      438,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom3",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx2",
     "maxclass": "live.text",
     "patching_rect": [
      380,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      489,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer3",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg2",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      410,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde3"
    }
   },
   {
    "box": {
     "id": "rv2",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      320,
      1296,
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
     "id": "rt2",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      320,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb2",
     "maxclass": "newobj",
     "text": "prepend bouge 3",
     "patching_rect": [
      380,
      1322,
      90,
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
     "id": "rp2",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      320,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte3"
    }
   },
   {
    "box": {
     "id": "rm2",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      320,
      1374,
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
     "id": "rd2",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      320,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri2",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      320,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang3"
    }
   },
   {
    "box": {
     "id": "rk2",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      370,
      1432,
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
     "id": "rr2",
     "maxclass": "newobj",
     "text": "prepend retirer 3",
     "patching_rect": [
      410,
      1220,
      90,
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
     "id": "rz2",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      410,
      1200,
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
     "id": "r3",
     "maxclass": "live.dial",
     "patching_rect": [
      470,
      1200,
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
      447,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 4",
       "parameter_shortname": "Reglage 4",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 4",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn3",
     "maxclass": "comment",
     "patching_rect": [
      470,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      438,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom4",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx3",
     "maxclass": "live.text",
     "patching_rect": [
      530,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      489,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer4",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg3",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      560,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde4"
    }
   },
   {
    "box": {
     "id": "rv3",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      470,
      1296,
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
     "id": "rt3",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      470,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb3",
     "maxclass": "newobj",
     "text": "prepend bouge 4",
     "patching_rect": [
      530,
      1322,
      90,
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
     "id": "rp3",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      470,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte4"
    }
   },
   {
    "box": {
     "id": "rm3",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      470,
      1374,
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
     "id": "rd3",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      470,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri3",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      470,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang4"
    }
   },
   {
    "box": {
     "id": "rk3",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      520,
      1432,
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
     "id": "rr3",
     "maxclass": "newobj",
     "text": "prepend retirer 4",
     "patching_rect": [
      560,
      1220,
      90,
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
     "id": "rz3",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      560,
      1200,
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
     "id": "r4",
     "maxclass": "live.dial",
     "patching_rect": [
      620,
      1200,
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
      513,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 5",
       "parameter_shortname": "Reglage 5",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 5",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn4",
     "maxclass": "comment",
     "patching_rect": [
      620,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      504,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom5",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx4",
     "maxclass": "live.text",
     "patching_rect": [
      680,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      555,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer5",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg4",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      710,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde5"
    }
   },
   {
    "box": {
     "id": "rv4",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      620,
      1296,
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
     "id": "rt4",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      620,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb4",
     "maxclass": "newobj",
     "text": "prepend bouge 5",
     "patching_rect": [
      680,
      1322,
      90,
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
     "id": "rp4",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      620,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte5"
    }
   },
   {
    "box": {
     "id": "rm4",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      620,
      1374,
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
     "id": "rd4",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      620,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri4",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      620,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang5"
    }
   },
   {
    "box": {
     "id": "rk4",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      670,
      1432,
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
     "id": "rr4",
     "maxclass": "newobj",
     "text": "prepend retirer 5",
     "patching_rect": [
      710,
      1220,
      90,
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
     "id": "rz4",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      710,
      1200,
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
     "id": "r5",
     "maxclass": "live.dial",
     "patching_rect": [
      770,
      1200,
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
      513,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 6",
       "parameter_shortname": "Reglage 6",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 6",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn5",
     "maxclass": "comment",
     "patching_rect": [
      770,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      504,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom6",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx5",
     "maxclass": "live.text",
     "patching_rect": [
      830,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      555,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer6",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg5",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      860,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde6"
    }
   },
   {
    "box": {
     "id": "rv5",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      770,
      1296,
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
     "id": "rt5",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      770,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb5",
     "maxclass": "newobj",
     "text": "prepend bouge 6",
     "patching_rect": [
      830,
      1322,
      90,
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
     "id": "rp5",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      770,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte6"
    }
   },
   {
    "box": {
     "id": "rm5",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      770,
      1374,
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
     "id": "rd5",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      770,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri5",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      770,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang6"
    }
   },
   {
    "box": {
     "id": "rk5",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      820,
      1432,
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
     "id": "rr5",
     "maxclass": "newobj",
     "text": "prepend retirer 6",
     "patching_rect": [
      860,
      1220,
      90,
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
     "id": "rz5",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      860,
      1200,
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
     "id": "r6",
     "maxclass": "live.dial",
     "patching_rect": [
      920,
      1200,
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
      579,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 7",
       "parameter_shortname": "Reglage 7",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 7",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn6",
     "maxclass": "comment",
     "patching_rect": [
      920,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      570,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom7",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx6",
     "maxclass": "live.text",
     "patching_rect": [
      980,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      621,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer7",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg6",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      1010,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde7"
    }
   },
   {
    "box": {
     "id": "rv6",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      920,
      1296,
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
     "id": "rt6",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      920,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb6",
     "maxclass": "newobj",
     "text": "prepend bouge 7",
     "patching_rect": [
      980,
      1322,
      90,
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
     "id": "rp6",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      920,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte7"
    }
   },
   {
    "box": {
     "id": "rm6",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      920,
      1374,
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
     "id": "rd6",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      920,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri6",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      920,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang7"
    }
   },
   {
    "box": {
     "id": "rk6",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      970,
      1432,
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
     "id": "rr6",
     "maxclass": "newobj",
     "text": "prepend retirer 7",
     "patching_rect": [
      1010,
      1220,
      90,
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
     "id": "rz6",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      1010,
      1200,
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
     "id": "r7",
     "maxclass": "live.dial",
     "patching_rect": [
      1070,
      1200,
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
      579,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 8",
       "parameter_shortname": "Reglage 8",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 8",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn7",
     "maxclass": "comment",
     "patching_rect": [
      1070,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      570,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom8",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx7",
     "maxclass": "live.text",
     "patching_rect": [
      1130,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      621,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer8",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg7",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      1160,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde8"
    }
   },
   {
    "box": {
     "id": "rv7",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1070,
      1296,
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
     "id": "rt7",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      1070,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb7",
     "maxclass": "newobj",
     "text": "prepend bouge 8",
     "patching_rect": [
      1130,
      1322,
      90,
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
     "id": "rp7",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      1070,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte8"
    }
   },
   {
    "box": {
     "id": "rm7",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1070,
      1374,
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
     "id": "rd7",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      1070,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri7",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      1070,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang8"
    }
   },
   {
    "box": {
     "id": "rk7",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      1120,
      1432,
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
     "id": "rr7",
     "maxclass": "newobj",
     "text": "prepend retirer 8",
     "patching_rect": [
      1160,
      1220,
      90,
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
     "id": "rz7",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      1160,
      1200,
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
     "id": "r8",
     "maxclass": "live.dial",
     "patching_rect": [
      1220,
      1200,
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
      645,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 9",
       "parameter_shortname": "Reglage 9",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 9",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn8",
     "maxclass": "comment",
     "patching_rect": [
      1220,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      636,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom9",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx8",
     "maxclass": "live.text",
     "patching_rect": [
      1280,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      687,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer9",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg8",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      1310,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde9"
    }
   },
   {
    "box": {
     "id": "rv8",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1220,
      1296,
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
     "id": "rt8",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      1220,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb8",
     "maxclass": "newobj",
     "text": "prepend bouge 9",
     "patching_rect": [
      1280,
      1322,
      90,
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
     "id": "rp8",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      1220,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte9"
    }
   },
   {
    "box": {
     "id": "rm8",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1220,
      1374,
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
     "id": "rd8",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      1220,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri8",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      1220,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang9"
    }
   },
   {
    "box": {
     "id": "rk8",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      1270,
      1432,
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
     "id": "rr8",
     "maxclass": "newobj",
     "text": "prepend retirer 9",
     "patching_rect": [
      1310,
      1220,
      90,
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
     "id": "rz8",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      1310,
      1200,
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
     "id": "r9",
     "maxclass": "live.dial",
     "patching_rect": [
      1370,
      1200,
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
      645,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 10",
       "parameter_shortname": "Reglage 10",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 10",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn9",
     "maxclass": "comment",
     "patching_rect": [
      1370,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      636,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom10",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx9",
     "maxclass": "live.text",
     "patching_rect": [
      1430,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      687,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer10",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg9",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      1460,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde10"
    }
   },
   {
    "box": {
     "id": "rv9",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1370,
      1296,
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
     "id": "rt9",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      1370,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb9",
     "maxclass": "newobj",
     "text": "prepend bouge 10",
     "patching_rect": [
      1430,
      1322,
      90,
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
     "id": "rp9",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      1370,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte10"
    }
   },
   {
    "box": {
     "id": "rm9",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1370,
      1374,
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
     "id": "rd9",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      1370,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri9",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      1370,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang10"
    }
   },
   {
    "box": {
     "id": "rk9",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      1420,
      1432,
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
     "id": "rr9",
     "maxclass": "newobj",
     "text": "prepend retirer 10",
     "patching_rect": [
      1460,
      1220,
      90,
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
     "id": "rz9",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      1460,
      1200,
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
     "id": "r10",
     "maxclass": "live.dial",
     "patching_rect": [
      1520,
      1200,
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
      711,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 11",
       "parameter_shortname": "Reglage 11",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 11",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn10",
     "maxclass": "comment",
     "patching_rect": [
      1520,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      702,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom11",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx10",
     "maxclass": "live.text",
     "patching_rect": [
      1580,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      753,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer11",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg10",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      1610,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde11"
    }
   },
   {
    "box": {
     "id": "rv10",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1520,
      1296,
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
     "id": "rt10",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      1520,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb10",
     "maxclass": "newobj",
     "text": "prepend bouge 11",
     "patching_rect": [
      1580,
      1322,
      90,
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
     "id": "rp10",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      1520,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte11"
    }
   },
   {
    "box": {
     "id": "rm10",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1520,
      1374,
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
     "id": "rd10",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      1520,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri10",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      1520,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang11"
    }
   },
   {
    "box": {
     "id": "rk10",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      1570,
      1432,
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
     "id": "rr10",
     "maxclass": "newobj",
     "text": "prepend retirer 11",
     "patching_rect": [
      1610,
      1220,
      90,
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
     "id": "rz10",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      1610,
      1200,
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
     "id": "r11",
     "maxclass": "live.dial",
     "patching_rect": [
      1670,
      1200,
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
      711,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 12",
       "parameter_shortname": "Reglage 12",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 12",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn11",
     "maxclass": "comment",
     "patching_rect": [
      1670,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      702,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom12",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx11",
     "maxclass": "live.text",
     "patching_rect": [
      1730,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      753,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer12",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg11",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      1760,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde12"
    }
   },
   {
    "box": {
     "id": "rv11",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1670,
      1296,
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
     "id": "rt11",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      1670,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb11",
     "maxclass": "newobj",
     "text": "prepend bouge 12",
     "patching_rect": [
      1730,
      1322,
      90,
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
     "id": "rp11",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      1670,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte12"
    }
   },
   {
    "box": {
     "id": "rm11",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1670,
      1374,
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
     "id": "rd11",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      1670,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri11",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      1670,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang12"
    }
   },
   {
    "box": {
     "id": "rk11",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      1720,
      1432,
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
     "id": "rr11",
     "maxclass": "newobj",
     "text": "prepend retirer 12",
     "patching_rect": [
      1760,
      1220,
      90,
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
     "id": "rz11",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      1760,
      1200,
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
     "id": "r12",
     "maxclass": "live.dial",
     "patching_rect": [
      1820,
      1200,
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
      777,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 13",
       "parameter_shortname": "Reglage 13",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 13",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn12",
     "maxclass": "comment",
     "patching_rect": [
      1820,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      768,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom13",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx12",
     "maxclass": "live.text",
     "patching_rect": [
      1880,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      819,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer13",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg12",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      1910,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde13"
    }
   },
   {
    "box": {
     "id": "rv12",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1820,
      1296,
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
     "id": "rt12",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      1820,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb12",
     "maxclass": "newobj",
     "text": "prepend bouge 13",
     "patching_rect": [
      1880,
      1322,
      90,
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
     "id": "rp12",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      1820,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte13"
    }
   },
   {
    "box": {
     "id": "rm12",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1820,
      1374,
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
     "id": "rd12",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      1820,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri12",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      1820,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang13"
    }
   },
   {
    "box": {
     "id": "rk12",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      1870,
      1432,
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
     "id": "rr12",
     "maxclass": "newobj",
     "text": "prepend retirer 13",
     "patching_rect": [
      1910,
      1220,
      90,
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
     "id": "rz12",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      1910,
      1200,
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
     "id": "r13",
     "maxclass": "live.dial",
     "patching_rect": [
      1970,
      1200,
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
      777,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 14",
       "parameter_shortname": "Reglage 14",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 14",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn13",
     "maxclass": "comment",
     "patching_rect": [
      1970,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      768,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom14",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx13",
     "maxclass": "live.text",
     "patching_rect": [
      2030,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      819,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer14",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg13",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      2060,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde14"
    }
   },
   {
    "box": {
     "id": "rv13",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      1970,
      1296,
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
     "id": "rt13",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      1970,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb13",
     "maxclass": "newobj",
     "text": "prepend bouge 14",
     "patching_rect": [
      2030,
      1322,
      90,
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
     "id": "rp13",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      1970,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte14"
    }
   },
   {
    "box": {
     "id": "rm13",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      1970,
      1374,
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
     "id": "rd13",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      1970,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri13",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      1970,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang14"
    }
   },
   {
    "box": {
     "id": "rk13",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      2020,
      1432,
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
     "id": "rr13",
     "maxclass": "newobj",
     "text": "prepend retirer 14",
     "patching_rect": [
      2060,
      1220,
      90,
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
     "id": "rz13",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      2060,
      1200,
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
     "id": "r14",
     "maxclass": "live.dial",
     "patching_rect": [
      2120,
      1200,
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
      843,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 15",
       "parameter_shortname": "Reglage 15",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 15",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn14",
     "maxclass": "comment",
     "patching_rect": [
      2120,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      834,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom15",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx14",
     "maxclass": "live.text",
     "patching_rect": [
      2180,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      885,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer15",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg14",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      2210,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde15"
    }
   },
   {
    "box": {
     "id": "rv14",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      2120,
      1296,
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
     "id": "rt14",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      2120,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb14",
     "maxclass": "newobj",
     "text": "prepend bouge 15",
     "patching_rect": [
      2180,
      1322,
      90,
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
     "id": "rp14",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      2120,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte15"
    }
   },
   {
    "box": {
     "id": "rm14",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      2120,
      1374,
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
     "id": "rd14",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      2120,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri14",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      2120,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang15"
    }
   },
   {
    "box": {
     "id": "rk14",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      2170,
      1432,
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
     "id": "rr14",
     "maxclass": "newobj",
     "text": "prepend retirer 15",
     "patching_rect": [
      2210,
      1220,
      90,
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
     "id": "rz14",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      2210,
      1200,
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
     "id": "r15",
     "maxclass": "live.dial",
     "patching_rect": [
      2270,
      1200,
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
      843,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 16",
       "parameter_shortname": "Reglage 16",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 16",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn15",
     "maxclass": "comment",
     "patching_rect": [
      2270,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      834,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom16",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx15",
     "maxclass": "live.text",
     "patching_rect": [
      2330,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      885,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer16",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg15",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      2360,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde16"
    }
   },
   {
    "box": {
     "id": "rv15",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      2270,
      1296,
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
     "id": "rt15",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      2270,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb15",
     "maxclass": "newobj",
     "text": "prepend bouge 16",
     "patching_rect": [
      2330,
      1322,
      90,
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
     "id": "rp15",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      2270,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte16"
    }
   },
   {
    "box": {
     "id": "rm15",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      2270,
      1374,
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
     "id": "rd15",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      2270,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri15",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      2270,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang16"
    }
   },
   {
    "box": {
     "id": "rk15",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      2320,
      1432,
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
     "id": "rr15",
     "maxclass": "newobj",
     "text": "prepend retirer 16",
     "patching_rect": [
      2360,
      1220,
      90,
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
     "id": "rz15",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      2360,
      1200,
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
     "id": "r16",
     "maxclass": "live.dial",
     "patching_rect": [
      2420,
      1200,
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
      909,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 17",
       "parameter_shortname": "Reglage 17",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 17",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn16",
     "maxclass": "comment",
     "patching_rect": [
      2420,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      900,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom17",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx16",
     "maxclass": "live.text",
     "patching_rect": [
      2480,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      951,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer17",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg16",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      2510,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde17"
    }
   },
   {
    "box": {
     "id": "rv16",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      2420,
      1296,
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
     "id": "rt16",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      2420,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb16",
     "maxclass": "newobj",
     "text": "prepend bouge 17",
     "patching_rect": [
      2480,
      1322,
      90,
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
     "id": "rp16",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      2420,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte17"
    }
   },
   {
    "box": {
     "id": "rm16",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      2420,
      1374,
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
     "id": "rd16",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      2420,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri16",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      2420,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang17"
    }
   },
   {
    "box": {
     "id": "rk16",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      2470,
      1432,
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
     "id": "rr16",
     "maxclass": "newobj",
     "text": "prepend retirer 17",
     "patching_rect": [
      2510,
      1220,
      90,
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
     "id": "rz16",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      2510,
      1200,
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
     "id": "r17",
     "maxclass": "live.dial",
     "patching_rect": [
      2570,
      1200,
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
      909,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 18",
       "parameter_shortname": "Reglage 18",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 18",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn17",
     "maxclass": "comment",
     "patching_rect": [
      2570,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      900,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom18",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx17",
     "maxclass": "live.text",
     "patching_rect": [
      2630,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      951,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer18",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg17",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      2660,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde18"
    }
   },
   {
    "box": {
     "id": "rv17",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      2570,
      1296,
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
     "id": "rt17",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      2570,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb17",
     "maxclass": "newobj",
     "text": "prepend bouge 18",
     "patching_rect": [
      2630,
      1322,
      90,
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
     "id": "rp17",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      2570,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte18"
    }
   },
   {
    "box": {
     "id": "rm17",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      2570,
      1374,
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
     "id": "rd17",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      2570,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri17",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      2570,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang18"
    }
   },
   {
    "box": {
     "id": "rk17",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      2620,
      1432,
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
     "id": "rr17",
     "maxclass": "newobj",
     "text": "prepend retirer 18",
     "patching_rect": [
      2660,
      1220,
      90,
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
     "id": "rz17",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      2660,
      1200,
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
     "id": "r18",
     "maxclass": "live.dial",
     "patching_rect": [
      2720,
      1200,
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
      975,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 19",
       "parameter_shortname": "Reglage 19",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 19",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn18",
     "maxclass": "comment",
     "patching_rect": [
      2720,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      966,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom19",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx18",
     "maxclass": "live.text",
     "patching_rect": [
      2780,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1017,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer19",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg18",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      2810,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde19"
    }
   },
   {
    "box": {
     "id": "rv18",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      2720,
      1296,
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
     "id": "rt18",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      2720,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb18",
     "maxclass": "newobj",
     "text": "prepend bouge 19",
     "patching_rect": [
      2780,
      1322,
      90,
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
     "id": "rp18",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      2720,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte19"
    }
   },
   {
    "box": {
     "id": "rm18",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      2720,
      1374,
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
     "id": "rd18",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      2720,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri18",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      2720,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang19"
    }
   },
   {
    "box": {
     "id": "rk18",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      2770,
      1432,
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
     "id": "rr18",
     "maxclass": "newobj",
     "text": "prepend retirer 19",
     "patching_rect": [
      2810,
      1220,
      90,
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
     "id": "rz18",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      2810,
      1200,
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
     "id": "r19",
     "maxclass": "live.dial",
     "patching_rect": [
      2870,
      1200,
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
      975,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 20",
       "parameter_shortname": "Reglage 20",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 20",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn19",
     "maxclass": "comment",
     "patching_rect": [
      2870,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      966,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom20",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx19",
     "maxclass": "live.text",
     "patching_rect": [
      2930,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1017,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer20",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg19",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      2960,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde20"
    }
   },
   {
    "box": {
     "id": "rv19",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      2870,
      1296,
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
     "id": "rt19",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      2870,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb19",
     "maxclass": "newobj",
     "text": "prepend bouge 20",
     "patching_rect": [
      2930,
      1322,
      90,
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
     "id": "rp19",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      2870,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte20"
    }
   },
   {
    "box": {
     "id": "rm19",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      2870,
      1374,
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
     "id": "rd19",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      2870,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri19",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      2870,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang20"
    }
   },
   {
    "box": {
     "id": "rk19",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      2920,
      1432,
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
     "id": "rr19",
     "maxclass": "newobj",
     "text": "prepend retirer 20",
     "patching_rect": [
      2960,
      1220,
      90,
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
     "id": "rz19",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      2960,
      1200,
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
     "id": "r20",
     "maxclass": "live.dial",
     "patching_rect": [
      3020,
      1200,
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
      1041,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 21",
       "parameter_shortname": "Reglage 21",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 21",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn20",
     "maxclass": "comment",
     "patching_rect": [
      3020,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      1032,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom21",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx20",
     "maxclass": "live.text",
     "patching_rect": [
      3080,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1083,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer21",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg20",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      3110,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde21"
    }
   },
   {
    "box": {
     "id": "rv20",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      3020,
      1296,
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
     "id": "rt20",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      3020,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb20",
     "maxclass": "newobj",
     "text": "prepend bouge 21",
     "patching_rect": [
      3080,
      1322,
      90,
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
     "id": "rp20",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      3020,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte21"
    }
   },
   {
    "box": {
     "id": "rm20",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      3020,
      1374,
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
     "id": "rd20",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      3020,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri20",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      3020,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang21"
    }
   },
   {
    "box": {
     "id": "rk20",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      3070,
      1432,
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
     "id": "rr20",
     "maxclass": "newobj",
     "text": "prepend retirer 21",
     "patching_rect": [
      3110,
      1220,
      90,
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
     "id": "rz20",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      3110,
      1200,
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
     "id": "r21",
     "maxclass": "live.dial",
     "patching_rect": [
      3170,
      1200,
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
      1041,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 22",
       "parameter_shortname": "Reglage 22",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 22",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn21",
     "maxclass": "comment",
     "patching_rect": [
      3170,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      1032,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom22",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx21",
     "maxclass": "live.text",
     "patching_rect": [
      3230,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1083,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer22",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg21",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      3260,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde22"
    }
   },
   {
    "box": {
     "id": "rv21",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      3170,
      1296,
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
     "id": "rt21",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      3170,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb21",
     "maxclass": "newobj",
     "text": "prepend bouge 22",
     "patching_rect": [
      3230,
      1322,
      90,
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
     "id": "rp21",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      3170,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte22"
    }
   },
   {
    "box": {
     "id": "rm21",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      3170,
      1374,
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
     "id": "rd21",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      3170,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri21",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      3170,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang22"
    }
   },
   {
    "box": {
     "id": "rk21",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      3220,
      1432,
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
     "id": "rr21",
     "maxclass": "newobj",
     "text": "prepend retirer 22",
     "patching_rect": [
      3260,
      1220,
      90,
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
     "id": "rz21",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      3260,
      1200,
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
     "id": "r22",
     "maxclass": "live.dial",
     "patching_rect": [
      3320,
      1200,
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
      1107,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 23",
       "parameter_shortname": "Reglage 23",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 23",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn22",
     "maxclass": "comment",
     "patching_rect": [
      3320,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      1098,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom23",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx22",
     "maxclass": "live.text",
     "patching_rect": [
      3380,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1149,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer23",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg22",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      3410,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde23"
    }
   },
   {
    "box": {
     "id": "rv22",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      3320,
      1296,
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
     "id": "rt22",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      3320,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb22",
     "maxclass": "newobj",
     "text": "prepend bouge 23",
     "patching_rect": [
      3380,
      1322,
      90,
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
     "id": "rp22",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      3320,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte23"
    }
   },
   {
    "box": {
     "id": "rm22",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      3320,
      1374,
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
     "id": "rd22",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      3320,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri22",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      3320,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang23"
    }
   },
   {
    "box": {
     "id": "rk22",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      3370,
      1432,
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
     "id": "rr22",
     "maxclass": "newobj",
     "text": "prepend retirer 23",
     "patching_rect": [
      3410,
      1220,
      90,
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
     "id": "rz22",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      3410,
      1200,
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
     "id": "r23",
     "maxclass": "live.dial",
     "patching_rect": [
      3470,
      1200,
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
      1107,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 24",
       "parameter_shortname": "Reglage 24",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 24",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn23",
     "maxclass": "comment",
     "patching_rect": [
      3470,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      1098,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom24",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx23",
     "maxclass": "live.text",
     "patching_rect": [
      3530,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1149,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer24",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg23",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      3560,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde24"
    }
   },
   {
    "box": {
     "id": "rv23",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      3470,
      1296,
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
     "id": "rt23",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      3470,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb23",
     "maxclass": "newobj",
     "text": "prepend bouge 24",
     "patching_rect": [
      3530,
      1322,
      90,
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
     "id": "rp23",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      3470,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte24"
    }
   },
   {
    "box": {
     "id": "rm23",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      3470,
      1374,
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
     "id": "rd23",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      3470,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri23",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      3470,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang24"
    }
   },
   {
    "box": {
     "id": "rk23",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      3520,
      1432,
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
     "id": "rr23",
     "maxclass": "newobj",
     "text": "prepend retirer 24",
     "patching_rect": [
      3560,
      1220,
      90,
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
     "id": "rz23",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      3560,
      1200,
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
     "id": "r24",
     "maxclass": "live.dial",
     "patching_rect": [
      3620,
      1200,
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
      1173,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 25",
       "parameter_shortname": "Reglage 25",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 25",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn24",
     "maxclass": "comment",
     "patching_rect": [
      3620,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      1164,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom25",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx24",
     "maxclass": "live.text",
     "patching_rect": [
      3680,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1215,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer25",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg24",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      3710,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde25"
    }
   },
   {
    "box": {
     "id": "rv24",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      3620,
      1296,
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
     "id": "rt24",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      3620,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb24",
     "maxclass": "newobj",
     "text": "prepend bouge 25",
     "patching_rect": [
      3680,
      1322,
      90,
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
     "id": "rp24",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      3620,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte25"
    }
   },
   {
    "box": {
     "id": "rm24",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      3620,
      1374,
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
     "id": "rd24",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      3620,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri24",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      3620,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang25"
    }
   },
   {
    "box": {
     "id": "rk24",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      3670,
      1432,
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
     "id": "rr24",
     "maxclass": "newobj",
     "text": "prepend retirer 25",
     "patching_rect": [
      3710,
      1220,
      90,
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
     "id": "rz24",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      3710,
      1200,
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
     "id": "r25",
     "maxclass": "live.dial",
     "patching_rect": [
      3770,
      1200,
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
      1173,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 26",
       "parameter_shortname": "Reglage 26",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 26",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn25",
     "maxclass": "comment",
     "patching_rect": [
      3770,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      1164,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom26",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx25",
     "maxclass": "live.text",
     "patching_rect": [
      3830,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1215,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer26",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg25",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      3860,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde26"
    }
   },
   {
    "box": {
     "id": "rv25",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      3770,
      1296,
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
     "id": "rt25",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      3770,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb25",
     "maxclass": "newobj",
     "text": "prepend bouge 26",
     "patching_rect": [
      3830,
      1322,
      90,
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
     "id": "rp25",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      3770,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte26"
    }
   },
   {
    "box": {
     "id": "rm25",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      3770,
      1374,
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
     "id": "rd25",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      3770,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri25",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      3770,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang26"
    }
   },
   {
    "box": {
     "id": "rk25",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      3820,
      1432,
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
     "id": "rr25",
     "maxclass": "newobj",
     "text": "prepend retirer 26",
     "patching_rect": [
      3860,
      1220,
      90,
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
     "id": "rz25",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      3860,
      1200,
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
     "id": "r26",
     "maxclass": "live.dial",
     "patching_rect": [
      3920,
      1200,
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
      1239,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 27",
       "parameter_shortname": "Reglage 27",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 27",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn26",
     "maxclass": "comment",
     "patching_rect": [
      3920,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      1230,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom27",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx26",
     "maxclass": "live.text",
     "patching_rect": [
      3980,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1281,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer27",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg26",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      4010,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde27"
    }
   },
   {
    "box": {
     "id": "rv26",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      3920,
      1296,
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
     "id": "rt26",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      3920,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb26",
     "maxclass": "newobj",
     "text": "prepend bouge 27",
     "patching_rect": [
      3980,
      1322,
      90,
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
     "id": "rp26",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      3920,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte27"
    }
   },
   {
    "box": {
     "id": "rm26",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      3920,
      1374,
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
     "id": "rd26",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      3920,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri26",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      3920,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang27"
    }
   },
   {
    "box": {
     "id": "rk26",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      3970,
      1432,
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
     "id": "rr26",
     "maxclass": "newobj",
     "text": "prepend retirer 27",
     "patching_rect": [
      4010,
      1220,
      90,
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
     "id": "rz26",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      4010,
      1200,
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
     "id": "r27",
     "maxclass": "live.dial",
     "patching_rect": [
      4070,
      1200,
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
      1239,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 28",
       "parameter_shortname": "Reglage 28",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 28",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn27",
     "maxclass": "comment",
     "patching_rect": [
      4070,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      1230,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom28",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx27",
     "maxclass": "live.text",
     "patching_rect": [
      4130,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1281,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer28",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg27",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      4160,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde28"
    }
   },
   {
    "box": {
     "id": "rv27",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      4070,
      1296,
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
     "id": "rt27",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      4070,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb27",
     "maxclass": "newobj",
     "text": "prepend bouge 28",
     "patching_rect": [
      4130,
      1322,
      90,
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
     "id": "rp27",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      4070,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte28"
    }
   },
   {
    "box": {
     "id": "rm27",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      4070,
      1374,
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
     "id": "rd27",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      4070,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri27",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      4070,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang28"
    }
   },
   {
    "box": {
     "id": "rk27",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      4120,
      1432,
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
     "id": "rr27",
     "maxclass": "newobj",
     "text": "prepend retirer 28",
     "patching_rect": [
      4160,
      1220,
      90,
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
     "id": "rz27",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      4160,
      1200,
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
     "id": "r28",
     "maxclass": "live.dial",
     "patching_rect": [
      4220,
      1200,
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
      1305,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 29",
       "parameter_shortname": "Reglage 29",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 29",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn28",
     "maxclass": "comment",
     "patching_rect": [
      4220,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      1296,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom29",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx28",
     "maxclass": "live.text",
     "patching_rect": [
      4280,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1347,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer29",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg28",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      4310,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde29"
    }
   },
   {
    "box": {
     "id": "rv28",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      4220,
      1296,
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
     "id": "rt28",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      4220,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb28",
     "maxclass": "newobj",
     "text": "prepend bouge 29",
     "patching_rect": [
      4280,
      1322,
      90,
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
     "id": "rp28",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      4220,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte29"
    }
   },
   {
    "box": {
     "id": "rm28",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      4220,
      1374,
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
     "id": "rd28",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      4220,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri28",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      4220,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang29"
    }
   },
   {
    "box": {
     "id": "rk28",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      4270,
      1432,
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
     "id": "rr28",
     "maxclass": "newobj",
     "text": "prepend retirer 29",
     "patching_rect": [
      4310,
      1220,
      90,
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
     "id": "rz28",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      4310,
      1200,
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
     "id": "r29",
     "maxclass": "live.dial",
     "patching_rect": [
      4370,
      1200,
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
      1305,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 30",
       "parameter_shortname": "Reglage 30",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 30",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn29",
     "maxclass": "comment",
     "patching_rect": [
      4370,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      1296,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom30",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx29",
     "maxclass": "live.text",
     "patching_rect": [
      4430,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1347,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer30",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg29",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      4460,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde30"
    }
   },
   {
    "box": {
     "id": "rv29",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      4370,
      1296,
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
     "id": "rt29",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      4370,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb29",
     "maxclass": "newobj",
     "text": "prepend bouge 30",
     "patching_rect": [
      4430,
      1322,
      90,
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
     "id": "rp29",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      4370,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte30"
    }
   },
   {
    "box": {
     "id": "rm29",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      4370,
      1374,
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
     "id": "rd29",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      4370,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri29",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      4370,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang30"
    }
   },
   {
    "box": {
     "id": "rk29",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      4420,
      1432,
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
     "id": "rr29",
     "maxclass": "newobj",
     "text": "prepend retirer 30",
     "patching_rect": [
      4460,
      1220,
      90,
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
     "id": "rz29",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      4460,
      1200,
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
     "id": "r30",
     "maxclass": "live.dial",
     "patching_rect": [
      4520,
      1200,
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
      1371,
      4,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 31",
       "parameter_shortname": "Reglage 31",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 31",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn30",
     "maxclass": "comment",
     "patching_rect": [
      4520,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      1362,
      42,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom31",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx30",
     "maxclass": "live.text",
     "patching_rect": [
      4580,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1413,
      4,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer31",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg30",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      4610,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde31"
    }
   },
   {
    "box": {
     "id": "rv30",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      4520,
      1296,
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
     "id": "rt30",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      4520,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb30",
     "maxclass": "newobj",
     "text": "prepend bouge 31",
     "patching_rect": [
      4580,
      1322,
      90,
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
     "id": "rp30",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      4520,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte31"
    }
   },
   {
    "box": {
     "id": "rm30",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      4520,
      1374,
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
     "id": "rd30",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      4520,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri30",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      4520,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang31"
    }
   },
   {
    "box": {
     "id": "rk30",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      4570,
      1432,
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
     "id": "rr30",
     "maxclass": "newobj",
     "text": "prepend retirer 31",
     "patching_rect": [
      4610,
      1220,
      90,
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
     "id": "rz30",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      4610,
      1200,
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
     "id": "r31",
     "maxclass": "live.dial",
     "patching_rect": [
      4670,
      1200,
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
      1371,
      86,
      44,
      48
     ],
     "parameter_enable": 1,
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Reglage 32",
       "parameter_shortname": "Reglage 32",
       "parameter_type": 0,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_unitstyle": 5
      }
     },
     "varname": "Reglage 32",
     "shownumber": 0,
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rn31",
     "maxclass": "comment",
     "patching_rect": [
      4670,
      1460,
      64,
      30
     ],
     "numinlets": 1,
     "numoutlets": 0,
     "outlettype": [],
     "presentation": 1,
     "presentation_rect": [
      1362,
      124,
      64,
      40
     ],
     "text": "",
     "fontsize": 8.5,
     "textjustification": 1,
     "linecount": 3,
     "varname": "nom32",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rx31",
     "maxclass": "live.text",
     "patching_rect": [
      4730,
      1200,
      14,
      14
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      1413,
      86,
      13,
      13
     ],
     "text": "x",
     "texton": "x",
     "mode": 0,
     "parameter_enable": 0,
     "varname": "retirer32",
     "hidden": 1
    }
   },
   {
    "box": {
     "id": "rg31",
     "maxclass": "newobj",
     "text": "float",
     "patching_rect": [
      4760,
      1270,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "float"
     ],
     "varname": "garde32"
    }
   },
   {
    "box": {
     "id": "rv31",
     "maxclass": "newobj",
     "text": "if abs($f1 - $f2) > 0.001 then $f1",
     "patching_rect": [
      4670,
      1296,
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
     "id": "rt31",
     "maxclass": "newobj",
     "text": "t f f f",
     "patching_rect": [
      4670,
      1322,
      50,
      22
     ],
     "numinlets": 1,
     "numoutlets": 3,
     "outlettype": [
      "float",
      "float",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "rb31",
     "maxclass": "newobj",
     "text": "prepend bouge 32",
     "patching_rect": [
      4730,
      1322,
      90,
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
     "id": "rp31",
     "maxclass": "newobj",
     "text": "gate 1 0",
     "patching_rect": [
      4670,
      1348,
      50,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      ""
     ],
     "varname": "porte32"
    }
   },
   {
    "box": {
     "id": "rm31",
     "maxclass": "newobj",
     "text": "* 0.01",
     "patching_rect": [
      4670,
      1374,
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
     "id": "rd31",
     "maxclass": "newobj",
     "text": "t b f",
     "patching_rect": [
      4670,
      1400,
      40,
      22
     ],
     "numinlets": 1,
     "numoutlets": 2,
     "outlettype": [
      "bang",
      "float"
     ]
    }
   },
   {
    "box": {
     "id": "ri31",
     "maxclass": "newobj",
     "text": "int",
     "patching_rect": [
      4670,
      1422,
      40,
      22
     ],
     "numinlets": 2,
     "numoutlets": 1,
     "outlettype": [
      "int"
     ],
     "varname": "rang32"
    }
   },
   {
    "box": {
     "id": "rk31",
     "maxclass": "newobj",
     "text": "pack 0 0.",
     "patching_rect": [
      4720,
      1432,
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
     "id": "rr31",
     "maxclass": "newobj",
     "text": "prepend retirer 32",
     "patching_rect": [
      4760,
      1220,
      90,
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
     "id": "rz31",
     "maxclass": "newobj",
     "text": "t 1",
     "patching_rect": [
      4760,
      1200,
      30,
      22
     ],
     "numinlets": 1,
     "numoutlets": 1,
     "outlettype": [
      "int"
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
   },
   {
    "patchline": {
     "source": [
      "cases",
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
      "trie",
      8
     ],
     "destination": [
      "retard",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "retard",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "conf",
      0
     ],
     "destination": [
      "pconf",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "pconf",
      0
     ],
     "destination": [
      "cases",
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
      "demarrer",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "demarrer",
      0
     ],
     "destination": [
      "cases",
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
      "horloge2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "horloge2",
      0
     ],
     "destination": [
      "releve2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "releve2",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r0",
      0
     ],
     "destination": [
      "rv0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg0",
      0
     ],
     "destination": [
      "rv0",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv0",
      0
     ],
     "destination": [
      "rt0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt0",
      2
     ],
     "destination": [
      "rv0",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt0",
      1
     ],
     "destination": [
      "rb0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb0",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt0",
      0
     ],
     "destination": [
      "rp0",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp0",
      0
     ],
     "destination": [
      "rm0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm0",
      0
     ],
     "destination": [
      "rd0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd0",
      1
     ],
     "destination": [
      "rk0",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd0",
      0
     ],
     "destination": [
      "ri0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri0",
      0
     ],
     "destination": [
      "rk0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk0",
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
      "rx0",
      0
     ],
     "destination": [
      "rz0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz0",
      0
     ],
     "destination": [
      "rr0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr0",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r1",
      0
     ],
     "destination": [
      "rv1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg1",
      0
     ],
     "destination": [
      "rv1",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv1",
      0
     ],
     "destination": [
      "rt1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt1",
      2
     ],
     "destination": [
      "rv1",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt1",
      1
     ],
     "destination": [
      "rb1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb1",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt1",
      0
     ],
     "destination": [
      "rp1",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp1",
      0
     ],
     "destination": [
      "rm1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm1",
      0
     ],
     "destination": [
      "rd1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd1",
      1
     ],
     "destination": [
      "rk1",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd1",
      0
     ],
     "destination": [
      "ri1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri1",
      0
     ],
     "destination": [
      "rk1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk1",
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
      "rx1",
      0
     ],
     "destination": [
      "rz1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz1",
      0
     ],
     "destination": [
      "rr1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr1",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r2",
      0
     ],
     "destination": [
      "rv2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg2",
      0
     ],
     "destination": [
      "rv2",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv2",
      0
     ],
     "destination": [
      "rt2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt2",
      2
     ],
     "destination": [
      "rv2",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt2",
      1
     ],
     "destination": [
      "rb2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb2",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt2",
      0
     ],
     "destination": [
      "rp2",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp2",
      0
     ],
     "destination": [
      "rm2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm2",
      0
     ],
     "destination": [
      "rd2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd2",
      1
     ],
     "destination": [
      "rk2",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd2",
      0
     ],
     "destination": [
      "ri2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri2",
      0
     ],
     "destination": [
      "rk2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk2",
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
      "rx2",
      0
     ],
     "destination": [
      "rz2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz2",
      0
     ],
     "destination": [
      "rr2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr2",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r3",
      0
     ],
     "destination": [
      "rv3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg3",
      0
     ],
     "destination": [
      "rv3",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv3",
      0
     ],
     "destination": [
      "rt3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt3",
      2
     ],
     "destination": [
      "rv3",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt3",
      1
     ],
     "destination": [
      "rb3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb3",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt3",
      0
     ],
     "destination": [
      "rp3",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp3",
      0
     ],
     "destination": [
      "rm3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm3",
      0
     ],
     "destination": [
      "rd3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd3",
      1
     ],
     "destination": [
      "rk3",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd3",
      0
     ],
     "destination": [
      "ri3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri3",
      0
     ],
     "destination": [
      "rk3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk3",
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
      "rx3",
      0
     ],
     "destination": [
      "rz3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz3",
      0
     ],
     "destination": [
      "rr3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr3",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r4",
      0
     ],
     "destination": [
      "rv4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg4",
      0
     ],
     "destination": [
      "rv4",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv4",
      0
     ],
     "destination": [
      "rt4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt4",
      2
     ],
     "destination": [
      "rv4",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt4",
      1
     ],
     "destination": [
      "rb4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb4",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt4",
      0
     ],
     "destination": [
      "rp4",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp4",
      0
     ],
     "destination": [
      "rm4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm4",
      0
     ],
     "destination": [
      "rd4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd4",
      1
     ],
     "destination": [
      "rk4",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd4",
      0
     ],
     "destination": [
      "ri4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri4",
      0
     ],
     "destination": [
      "rk4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk4",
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
      "rx4",
      0
     ],
     "destination": [
      "rz4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz4",
      0
     ],
     "destination": [
      "rr4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr4",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r5",
      0
     ],
     "destination": [
      "rv5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg5",
      0
     ],
     "destination": [
      "rv5",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv5",
      0
     ],
     "destination": [
      "rt5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt5",
      2
     ],
     "destination": [
      "rv5",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt5",
      1
     ],
     "destination": [
      "rb5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb5",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt5",
      0
     ],
     "destination": [
      "rp5",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp5",
      0
     ],
     "destination": [
      "rm5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm5",
      0
     ],
     "destination": [
      "rd5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd5",
      1
     ],
     "destination": [
      "rk5",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd5",
      0
     ],
     "destination": [
      "ri5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri5",
      0
     ],
     "destination": [
      "rk5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk5",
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
      "rx5",
      0
     ],
     "destination": [
      "rz5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz5",
      0
     ],
     "destination": [
      "rr5",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr5",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r6",
      0
     ],
     "destination": [
      "rv6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg6",
      0
     ],
     "destination": [
      "rv6",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv6",
      0
     ],
     "destination": [
      "rt6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt6",
      2
     ],
     "destination": [
      "rv6",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt6",
      1
     ],
     "destination": [
      "rb6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb6",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt6",
      0
     ],
     "destination": [
      "rp6",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp6",
      0
     ],
     "destination": [
      "rm6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm6",
      0
     ],
     "destination": [
      "rd6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd6",
      1
     ],
     "destination": [
      "rk6",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd6",
      0
     ],
     "destination": [
      "ri6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri6",
      0
     ],
     "destination": [
      "rk6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk6",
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
      "rx6",
      0
     ],
     "destination": [
      "rz6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz6",
      0
     ],
     "destination": [
      "rr6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr6",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r7",
      0
     ],
     "destination": [
      "rv7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg7",
      0
     ],
     "destination": [
      "rv7",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv7",
      0
     ],
     "destination": [
      "rt7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt7",
      2
     ],
     "destination": [
      "rv7",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt7",
      1
     ],
     "destination": [
      "rb7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb7",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt7",
      0
     ],
     "destination": [
      "rp7",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp7",
      0
     ],
     "destination": [
      "rm7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm7",
      0
     ],
     "destination": [
      "rd7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd7",
      1
     ],
     "destination": [
      "rk7",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd7",
      0
     ],
     "destination": [
      "ri7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri7",
      0
     ],
     "destination": [
      "rk7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk7",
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
      "rx7",
      0
     ],
     "destination": [
      "rz7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz7",
      0
     ],
     "destination": [
      "rr7",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr7",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r8",
      0
     ],
     "destination": [
      "rv8",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg8",
      0
     ],
     "destination": [
      "rv8",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv8",
      0
     ],
     "destination": [
      "rt8",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt8",
      2
     ],
     "destination": [
      "rv8",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt8",
      1
     ],
     "destination": [
      "rb8",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb8",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt8",
      0
     ],
     "destination": [
      "rp8",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp8",
      0
     ],
     "destination": [
      "rm8",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm8",
      0
     ],
     "destination": [
      "rd8",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd8",
      1
     ],
     "destination": [
      "rk8",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd8",
      0
     ],
     "destination": [
      "ri8",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri8",
      0
     ],
     "destination": [
      "rk8",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk8",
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
      "rx8",
      0
     ],
     "destination": [
      "rz8",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz8",
      0
     ],
     "destination": [
      "rr8",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr8",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r9",
      0
     ],
     "destination": [
      "rv9",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg9",
      0
     ],
     "destination": [
      "rv9",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv9",
      0
     ],
     "destination": [
      "rt9",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt9",
      2
     ],
     "destination": [
      "rv9",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt9",
      1
     ],
     "destination": [
      "rb9",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb9",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt9",
      0
     ],
     "destination": [
      "rp9",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp9",
      0
     ],
     "destination": [
      "rm9",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm9",
      0
     ],
     "destination": [
      "rd9",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd9",
      1
     ],
     "destination": [
      "rk9",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd9",
      0
     ],
     "destination": [
      "ri9",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri9",
      0
     ],
     "destination": [
      "rk9",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk9",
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
      "rx9",
      0
     ],
     "destination": [
      "rz9",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz9",
      0
     ],
     "destination": [
      "rr9",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr9",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r10",
      0
     ],
     "destination": [
      "rv10",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg10",
      0
     ],
     "destination": [
      "rv10",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv10",
      0
     ],
     "destination": [
      "rt10",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt10",
      2
     ],
     "destination": [
      "rv10",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt10",
      1
     ],
     "destination": [
      "rb10",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb10",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt10",
      0
     ],
     "destination": [
      "rp10",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp10",
      0
     ],
     "destination": [
      "rm10",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm10",
      0
     ],
     "destination": [
      "rd10",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd10",
      1
     ],
     "destination": [
      "rk10",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd10",
      0
     ],
     "destination": [
      "ri10",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri10",
      0
     ],
     "destination": [
      "rk10",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk10",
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
      "rx10",
      0
     ],
     "destination": [
      "rz10",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz10",
      0
     ],
     "destination": [
      "rr10",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr10",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r11",
      0
     ],
     "destination": [
      "rv11",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg11",
      0
     ],
     "destination": [
      "rv11",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv11",
      0
     ],
     "destination": [
      "rt11",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt11",
      2
     ],
     "destination": [
      "rv11",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt11",
      1
     ],
     "destination": [
      "rb11",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb11",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt11",
      0
     ],
     "destination": [
      "rp11",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp11",
      0
     ],
     "destination": [
      "rm11",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm11",
      0
     ],
     "destination": [
      "rd11",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd11",
      1
     ],
     "destination": [
      "rk11",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd11",
      0
     ],
     "destination": [
      "ri11",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri11",
      0
     ],
     "destination": [
      "rk11",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk11",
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
      "rx11",
      0
     ],
     "destination": [
      "rz11",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz11",
      0
     ],
     "destination": [
      "rr11",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr11",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r12",
      0
     ],
     "destination": [
      "rv12",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg12",
      0
     ],
     "destination": [
      "rv12",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv12",
      0
     ],
     "destination": [
      "rt12",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt12",
      2
     ],
     "destination": [
      "rv12",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt12",
      1
     ],
     "destination": [
      "rb12",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb12",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt12",
      0
     ],
     "destination": [
      "rp12",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp12",
      0
     ],
     "destination": [
      "rm12",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm12",
      0
     ],
     "destination": [
      "rd12",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd12",
      1
     ],
     "destination": [
      "rk12",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd12",
      0
     ],
     "destination": [
      "ri12",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri12",
      0
     ],
     "destination": [
      "rk12",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk12",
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
      "rx12",
      0
     ],
     "destination": [
      "rz12",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz12",
      0
     ],
     "destination": [
      "rr12",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr12",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r13",
      0
     ],
     "destination": [
      "rv13",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg13",
      0
     ],
     "destination": [
      "rv13",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv13",
      0
     ],
     "destination": [
      "rt13",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt13",
      2
     ],
     "destination": [
      "rv13",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt13",
      1
     ],
     "destination": [
      "rb13",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb13",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt13",
      0
     ],
     "destination": [
      "rp13",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp13",
      0
     ],
     "destination": [
      "rm13",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm13",
      0
     ],
     "destination": [
      "rd13",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd13",
      1
     ],
     "destination": [
      "rk13",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd13",
      0
     ],
     "destination": [
      "ri13",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri13",
      0
     ],
     "destination": [
      "rk13",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk13",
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
      "rx13",
      0
     ],
     "destination": [
      "rz13",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz13",
      0
     ],
     "destination": [
      "rr13",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr13",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r14",
      0
     ],
     "destination": [
      "rv14",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg14",
      0
     ],
     "destination": [
      "rv14",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv14",
      0
     ],
     "destination": [
      "rt14",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt14",
      2
     ],
     "destination": [
      "rv14",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt14",
      1
     ],
     "destination": [
      "rb14",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb14",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt14",
      0
     ],
     "destination": [
      "rp14",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp14",
      0
     ],
     "destination": [
      "rm14",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm14",
      0
     ],
     "destination": [
      "rd14",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd14",
      1
     ],
     "destination": [
      "rk14",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd14",
      0
     ],
     "destination": [
      "ri14",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri14",
      0
     ],
     "destination": [
      "rk14",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk14",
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
      "rx14",
      0
     ],
     "destination": [
      "rz14",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz14",
      0
     ],
     "destination": [
      "rr14",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr14",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r15",
      0
     ],
     "destination": [
      "rv15",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg15",
      0
     ],
     "destination": [
      "rv15",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv15",
      0
     ],
     "destination": [
      "rt15",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt15",
      2
     ],
     "destination": [
      "rv15",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt15",
      1
     ],
     "destination": [
      "rb15",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb15",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt15",
      0
     ],
     "destination": [
      "rp15",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp15",
      0
     ],
     "destination": [
      "rm15",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm15",
      0
     ],
     "destination": [
      "rd15",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd15",
      1
     ],
     "destination": [
      "rk15",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd15",
      0
     ],
     "destination": [
      "ri15",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri15",
      0
     ],
     "destination": [
      "rk15",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk15",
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
      "rx15",
      0
     ],
     "destination": [
      "rz15",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz15",
      0
     ],
     "destination": [
      "rr15",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr15",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r16",
      0
     ],
     "destination": [
      "rv16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg16",
      0
     ],
     "destination": [
      "rv16",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv16",
      0
     ],
     "destination": [
      "rt16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt16",
      2
     ],
     "destination": [
      "rv16",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt16",
      1
     ],
     "destination": [
      "rb16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb16",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt16",
      0
     ],
     "destination": [
      "rp16",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp16",
      0
     ],
     "destination": [
      "rm16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm16",
      0
     ],
     "destination": [
      "rd16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd16",
      1
     ],
     "destination": [
      "rk16",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd16",
      0
     ],
     "destination": [
      "ri16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri16",
      0
     ],
     "destination": [
      "rk16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk16",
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
      "rx16",
      0
     ],
     "destination": [
      "rz16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz16",
      0
     ],
     "destination": [
      "rr16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr16",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r17",
      0
     ],
     "destination": [
      "rv17",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg17",
      0
     ],
     "destination": [
      "rv17",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv17",
      0
     ],
     "destination": [
      "rt17",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt17",
      2
     ],
     "destination": [
      "rv17",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt17",
      1
     ],
     "destination": [
      "rb17",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb17",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt17",
      0
     ],
     "destination": [
      "rp17",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp17",
      0
     ],
     "destination": [
      "rm17",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm17",
      0
     ],
     "destination": [
      "rd17",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd17",
      1
     ],
     "destination": [
      "rk17",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd17",
      0
     ],
     "destination": [
      "ri17",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri17",
      0
     ],
     "destination": [
      "rk17",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk17",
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
      "rx17",
      0
     ],
     "destination": [
      "rz17",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz17",
      0
     ],
     "destination": [
      "rr17",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr17",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r18",
      0
     ],
     "destination": [
      "rv18",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg18",
      0
     ],
     "destination": [
      "rv18",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv18",
      0
     ],
     "destination": [
      "rt18",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt18",
      2
     ],
     "destination": [
      "rv18",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt18",
      1
     ],
     "destination": [
      "rb18",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb18",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt18",
      0
     ],
     "destination": [
      "rp18",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp18",
      0
     ],
     "destination": [
      "rm18",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm18",
      0
     ],
     "destination": [
      "rd18",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd18",
      1
     ],
     "destination": [
      "rk18",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd18",
      0
     ],
     "destination": [
      "ri18",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri18",
      0
     ],
     "destination": [
      "rk18",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk18",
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
      "rx18",
      0
     ],
     "destination": [
      "rz18",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz18",
      0
     ],
     "destination": [
      "rr18",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr18",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r19",
      0
     ],
     "destination": [
      "rv19",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg19",
      0
     ],
     "destination": [
      "rv19",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv19",
      0
     ],
     "destination": [
      "rt19",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt19",
      2
     ],
     "destination": [
      "rv19",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt19",
      1
     ],
     "destination": [
      "rb19",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb19",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt19",
      0
     ],
     "destination": [
      "rp19",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp19",
      0
     ],
     "destination": [
      "rm19",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm19",
      0
     ],
     "destination": [
      "rd19",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd19",
      1
     ],
     "destination": [
      "rk19",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd19",
      0
     ],
     "destination": [
      "ri19",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri19",
      0
     ],
     "destination": [
      "rk19",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk19",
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
      "rx19",
      0
     ],
     "destination": [
      "rz19",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz19",
      0
     ],
     "destination": [
      "rr19",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr19",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r20",
      0
     ],
     "destination": [
      "rv20",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg20",
      0
     ],
     "destination": [
      "rv20",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv20",
      0
     ],
     "destination": [
      "rt20",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt20",
      2
     ],
     "destination": [
      "rv20",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt20",
      1
     ],
     "destination": [
      "rb20",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb20",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt20",
      0
     ],
     "destination": [
      "rp20",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp20",
      0
     ],
     "destination": [
      "rm20",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm20",
      0
     ],
     "destination": [
      "rd20",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd20",
      1
     ],
     "destination": [
      "rk20",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd20",
      0
     ],
     "destination": [
      "ri20",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri20",
      0
     ],
     "destination": [
      "rk20",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk20",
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
      "rx20",
      0
     ],
     "destination": [
      "rz20",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz20",
      0
     ],
     "destination": [
      "rr20",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr20",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r21",
      0
     ],
     "destination": [
      "rv21",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg21",
      0
     ],
     "destination": [
      "rv21",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv21",
      0
     ],
     "destination": [
      "rt21",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt21",
      2
     ],
     "destination": [
      "rv21",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt21",
      1
     ],
     "destination": [
      "rb21",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb21",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt21",
      0
     ],
     "destination": [
      "rp21",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp21",
      0
     ],
     "destination": [
      "rm21",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm21",
      0
     ],
     "destination": [
      "rd21",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd21",
      1
     ],
     "destination": [
      "rk21",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd21",
      0
     ],
     "destination": [
      "ri21",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri21",
      0
     ],
     "destination": [
      "rk21",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk21",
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
      "rx21",
      0
     ],
     "destination": [
      "rz21",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz21",
      0
     ],
     "destination": [
      "rr21",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr21",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r22",
      0
     ],
     "destination": [
      "rv22",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg22",
      0
     ],
     "destination": [
      "rv22",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv22",
      0
     ],
     "destination": [
      "rt22",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt22",
      2
     ],
     "destination": [
      "rv22",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt22",
      1
     ],
     "destination": [
      "rb22",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb22",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt22",
      0
     ],
     "destination": [
      "rp22",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp22",
      0
     ],
     "destination": [
      "rm22",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm22",
      0
     ],
     "destination": [
      "rd22",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd22",
      1
     ],
     "destination": [
      "rk22",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd22",
      0
     ],
     "destination": [
      "ri22",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri22",
      0
     ],
     "destination": [
      "rk22",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk22",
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
      "rx22",
      0
     ],
     "destination": [
      "rz22",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz22",
      0
     ],
     "destination": [
      "rr22",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr22",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r23",
      0
     ],
     "destination": [
      "rv23",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg23",
      0
     ],
     "destination": [
      "rv23",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv23",
      0
     ],
     "destination": [
      "rt23",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt23",
      2
     ],
     "destination": [
      "rv23",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt23",
      1
     ],
     "destination": [
      "rb23",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb23",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt23",
      0
     ],
     "destination": [
      "rp23",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp23",
      0
     ],
     "destination": [
      "rm23",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm23",
      0
     ],
     "destination": [
      "rd23",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd23",
      1
     ],
     "destination": [
      "rk23",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd23",
      0
     ],
     "destination": [
      "ri23",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri23",
      0
     ],
     "destination": [
      "rk23",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk23",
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
      "rx23",
      0
     ],
     "destination": [
      "rz23",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz23",
      0
     ],
     "destination": [
      "rr23",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr23",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r24",
      0
     ],
     "destination": [
      "rv24",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg24",
      0
     ],
     "destination": [
      "rv24",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv24",
      0
     ],
     "destination": [
      "rt24",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt24",
      2
     ],
     "destination": [
      "rv24",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt24",
      1
     ],
     "destination": [
      "rb24",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb24",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt24",
      0
     ],
     "destination": [
      "rp24",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp24",
      0
     ],
     "destination": [
      "rm24",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm24",
      0
     ],
     "destination": [
      "rd24",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd24",
      1
     ],
     "destination": [
      "rk24",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd24",
      0
     ],
     "destination": [
      "ri24",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri24",
      0
     ],
     "destination": [
      "rk24",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk24",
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
      "rx24",
      0
     ],
     "destination": [
      "rz24",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz24",
      0
     ],
     "destination": [
      "rr24",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr24",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r25",
      0
     ],
     "destination": [
      "rv25",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg25",
      0
     ],
     "destination": [
      "rv25",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv25",
      0
     ],
     "destination": [
      "rt25",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt25",
      2
     ],
     "destination": [
      "rv25",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt25",
      1
     ],
     "destination": [
      "rb25",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb25",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt25",
      0
     ],
     "destination": [
      "rp25",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp25",
      0
     ],
     "destination": [
      "rm25",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm25",
      0
     ],
     "destination": [
      "rd25",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd25",
      1
     ],
     "destination": [
      "rk25",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd25",
      0
     ],
     "destination": [
      "ri25",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri25",
      0
     ],
     "destination": [
      "rk25",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk25",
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
      "rx25",
      0
     ],
     "destination": [
      "rz25",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz25",
      0
     ],
     "destination": [
      "rr25",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr25",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r26",
      0
     ],
     "destination": [
      "rv26",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg26",
      0
     ],
     "destination": [
      "rv26",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv26",
      0
     ],
     "destination": [
      "rt26",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt26",
      2
     ],
     "destination": [
      "rv26",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt26",
      1
     ],
     "destination": [
      "rb26",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb26",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt26",
      0
     ],
     "destination": [
      "rp26",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp26",
      0
     ],
     "destination": [
      "rm26",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm26",
      0
     ],
     "destination": [
      "rd26",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd26",
      1
     ],
     "destination": [
      "rk26",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd26",
      0
     ],
     "destination": [
      "ri26",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri26",
      0
     ],
     "destination": [
      "rk26",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk26",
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
      "rx26",
      0
     ],
     "destination": [
      "rz26",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz26",
      0
     ],
     "destination": [
      "rr26",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr26",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r27",
      0
     ],
     "destination": [
      "rv27",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg27",
      0
     ],
     "destination": [
      "rv27",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv27",
      0
     ],
     "destination": [
      "rt27",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt27",
      2
     ],
     "destination": [
      "rv27",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt27",
      1
     ],
     "destination": [
      "rb27",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb27",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt27",
      0
     ],
     "destination": [
      "rp27",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp27",
      0
     ],
     "destination": [
      "rm27",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm27",
      0
     ],
     "destination": [
      "rd27",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd27",
      1
     ],
     "destination": [
      "rk27",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd27",
      0
     ],
     "destination": [
      "ri27",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri27",
      0
     ],
     "destination": [
      "rk27",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk27",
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
      "rx27",
      0
     ],
     "destination": [
      "rz27",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz27",
      0
     ],
     "destination": [
      "rr27",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr27",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r28",
      0
     ],
     "destination": [
      "rv28",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg28",
      0
     ],
     "destination": [
      "rv28",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv28",
      0
     ],
     "destination": [
      "rt28",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt28",
      2
     ],
     "destination": [
      "rv28",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt28",
      1
     ],
     "destination": [
      "rb28",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb28",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt28",
      0
     ],
     "destination": [
      "rp28",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp28",
      0
     ],
     "destination": [
      "rm28",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm28",
      0
     ],
     "destination": [
      "rd28",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd28",
      1
     ],
     "destination": [
      "rk28",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd28",
      0
     ],
     "destination": [
      "ri28",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri28",
      0
     ],
     "destination": [
      "rk28",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk28",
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
      "rx28",
      0
     ],
     "destination": [
      "rz28",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz28",
      0
     ],
     "destination": [
      "rr28",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr28",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r29",
      0
     ],
     "destination": [
      "rv29",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg29",
      0
     ],
     "destination": [
      "rv29",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv29",
      0
     ],
     "destination": [
      "rt29",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt29",
      2
     ],
     "destination": [
      "rv29",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt29",
      1
     ],
     "destination": [
      "rb29",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb29",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt29",
      0
     ],
     "destination": [
      "rp29",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp29",
      0
     ],
     "destination": [
      "rm29",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm29",
      0
     ],
     "destination": [
      "rd29",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd29",
      1
     ],
     "destination": [
      "rk29",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd29",
      0
     ],
     "destination": [
      "ri29",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri29",
      0
     ],
     "destination": [
      "rk29",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk29",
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
      "rx29",
      0
     ],
     "destination": [
      "rz29",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz29",
      0
     ],
     "destination": [
      "rr29",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr29",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r30",
      0
     ],
     "destination": [
      "rv30",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg30",
      0
     ],
     "destination": [
      "rv30",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv30",
      0
     ],
     "destination": [
      "rt30",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt30",
      2
     ],
     "destination": [
      "rv30",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt30",
      1
     ],
     "destination": [
      "rb30",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb30",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt30",
      0
     ],
     "destination": [
      "rp30",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp30",
      0
     ],
     "destination": [
      "rm30",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm30",
      0
     ],
     "destination": [
      "rd30",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd30",
      1
     ],
     "destination": [
      "rk30",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd30",
      0
     ],
     "destination": [
      "ri30",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri30",
      0
     ],
     "destination": [
      "rk30",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk30",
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
      "rx30",
      0
     ],
     "destination": [
      "rz30",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz30",
      0
     ],
     "destination": [
      "rr30",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr30",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r31",
      0
     ],
     "destination": [
      "rv31",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rg31",
      0
     ],
     "destination": [
      "rv31",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rv31",
      0
     ],
     "destination": [
      "rt31",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt31",
      2
     ],
     "destination": [
      "rv31",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt31",
      1
     ],
     "destination": [
      "rb31",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rb31",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rt31",
      0
     ],
     "destination": [
      "rp31",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rp31",
      0
     ],
     "destination": [
      "rm31",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rm31",
      0
     ],
     "destination": [
      "rd31",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd31",
      1
     ],
     "destination": [
      "rk31",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rd31",
      0
     ],
     "destination": [
      "ri31",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ri31",
      0
     ],
     "destination": [
      "rk31",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rk31",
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
      "rx31",
      0
     ],
     "destination": [
      "rz31",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rz31",
      0
     ],
     "destination": [
      "rr31",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "rr31",
      0
     ],
     "destination": [
      "cases",
      0
     ]
    }
   }
  ]
 }
}