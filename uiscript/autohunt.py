# -*- coding: utf-8 -*-
# Auto Hunt layout modelled on the official Metin2 window (249 x 485).

SLOT_COUNT = 12
SLOT_COLUMNS = 6
SLOT_STEP_X = 37
SLOT_STEP_Y = 52
SLOT_START_X = 0
SLOT_START_Y = 0

SKILL_SLOTS = tuple(
	{"index": i, "x": (i % SLOT_COLUMNS) * SLOT_STEP_X,
	 "y": (i / SLOT_COLUMNS) * SLOT_STEP_Y, "width": 32, "height": 32}
	for i in xrange(SLOT_COUNT)
)

POTION_SLOTS = tuple(
	{"index": i, "x": (i % SLOT_COLUMNS) * SLOT_STEP_X,
	 "y": (i / SLOT_COLUMNS) * SLOT_STEP_Y, "width": 32, "height": 32}
	for i in xrange(SLOT_COUNT)
)

def MakeValueFields(prefix, row_start_y, value):
	fields = []
	for i in xrange(SLOT_COUNT):
		column = i % SLOT_COLUMNS
		row = i / SLOT_COLUMNS
		field_name = "%s_value_%d" % (prefix, i)
		fields.append({
			"name": field_name,
			"type": "slotbar",
			"x": 5 + column * SLOT_STEP_X,
			"y": row_start_y + row * SLOT_STEP_Y,
			"width": 32,
			"height": 16,
			"children": (
				{
					"name": field_name + "_text",
					"type": "text",
					"x": 0,
					"y": 1,
					"width": 32,
					"height": 14,
					"text": value,
					"horizontal_align": "center",
				},
			),
		})
	return tuple(fields)

def MakeSettingRow(name, text, y):
	return {
		"name": name + "_row",
		"type": "horizontalbar",
		"x": 8,
		"y": y,
		"width": 168,
		"height": 18,
		"children": (
			{
				"name": name + "_label",
				"type": "text",
				"x": 0,
				"y": 2,
				"width": 168,
				"height": 14,
				"text": text,
				"text_horizontal_align": "center",
			},
		),
	}

def MakeStateButton(name, y):
	return {
		"name": name + "_state",
		"type": "button",
		"x": 179,
		"y": y,
		"width": 42,
		"height": 18,
		"text": "Off",
		"default_image": "d:/ymir work/ui/public/small_button_01.sub",
		"over_image": "d:/ymir work/ui/public/small_button_02.sub",
		"down_image": "d:/ymir work/ui/public/small_button_03.sub",
	}

window = {
	"name": "AutoHunt",
	"x": 0,
	"y": 0,
	"width": 249,
	"height": 485,
	"style": ("movable", "float",),
	"align": "center",
	"children": (
		{
			"name": "board",
			"type": "board_with_titlebar",
			"x": 0,
			"y": 0,
			"width": 249,
			"height": 485,
			"title": "Auto-Hunt",
			"children": (
				{
					"name": "skills_panel",
					"type": "thinboard_circle",
					"x": 10,
					"y": 31,
					"width": 229,
					"height": 132,
					"children": (
						{"name": "skills_title", "type": "text", "x": 8, "y": 5, "text": "Habilidades"},
						{
							"name": "skill_slots",
							"type": "slot",
							"x": 6,
							"y": 22,
							"width": 217,
							"height": 84,
							"image": "d:/ymir work/ui/public/Slot_Base.sub",
							"slot": SKILL_SLOTS,
						},
					) + MakeValueFields("skill", 55, "0"),
				},
			},
		},
		{
			"name": "potions_panel",
			"type": "thinboard_circle",
			"x": 10,
			"y": 168,
			"width": 229,
			"height": 132,
			"children": (
				{"name": "potions_title", "type": "text", "x": 8, "y": 5, "text": "Poções"},
				{
					"name": "potion_slots",
					"type": "slot",
					"x": 6,
					"y": 22,
					"width": 217,
					"height": 84,
					"image": "d:/ymir work/ui/public/Slot_Base.sub",
					"slot": POTION_SLOTS,
				},
			) + MakeValueFields("potion", 55, "50"),
		},
		{
			"name": "settings_panel",
			"type": "thinboard_circle",
			"x": 10,
			"y": 305,
			"width": 229,
			"height": 132,
			"children": (
				{"name": "settings_title", "type": "text", "x": 8, "y": 5, "text": "Configurações"},
				MakeSettingRow("attack", "Atacar", 23),
				MakeStateButton("attack", 23),
				MakeSettingRow("focus", "Focus", 43),
				MakeStateButton("focus", 43),
				MakeSettingRow("potions", "Poções", 63),
				MakeStateButton("potions", 63),
				MakeSettingRow("skills", "Habilidades", 83),
				MakeStateButton("skills", 83),
				MakeSettingRow("resurrection", "Reviver", 103),
				MakeStateButton("resurrection", 103),
			),
		},
		{
			"name": "save_button",
			"type": "button",
			"x": 11,
			"y": 444,
			"width": 70,
			"height": 21,
			"text": "Salvar",
			"default_image": "d:/ymir work/ui/public/small_button_01.sub",
			"over_image": "d:/ymir work/ui/public/small_button_02.sub",
			"down_image": "d:/ymir work/ui/public/small_button_03.sub",
		},
		{
			"name": "start_button",
			"type": "button",
			"x": 89,
			"y": 444,
			"width": 70,
			"height": 21,
			"text": "Iniciar",
			"default_image": "d:/ymir work/ui/public/small_button_01.sub",
			"over_image": "d:/ymir work/ui/public/small_button_02.sub",
			"down_image": "d:/ymir work/ui/public/small_button_03.sub",
		},
		{
			"name": "stop_button",
			"type": "button",
			"x": 167,
			"y": 444,
			"width": 70,
			"height": 21,
			"text": "Parar",
			"default_image": "d:/ymir work/ui/public/small_button_01.sub",
			"over_image": "d:/ymir work/ui/public/small_button_02.sub",
			"down_image": "d:/ymir work/ui/public/small_button_03.sub",
		},
	),
}
