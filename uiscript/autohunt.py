# -*- coding: latin-1 -*-
#auto_hunt: Auto Hunt layout, slots, target filter, and Focus range panels.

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
		value_field = {
			"name": field_name,
			"type": "slotbar",
			"x": 5 + column * SLOT_STEP_X,
			"y": row_start_y + row * SLOT_STEP_Y,
			"width": 32,
			"height": 16,
		}
		if prefix in ("skill", "potion"):
			value_field["children"] = ({
				"name": field_name + "_text",
				"type": "editline",
				"x": 0,
				"y": 1,
				"width": 32,
				"height": 14,
				"text": value,
				"input_limit": 4,
				"only_number": 1,
			},)
		else:
			value_field["children"] = ({
				"name": field_name + "_text",
				"type": "text",
				"x": 0,
				"y": 1,
				"width": 32,
				"height": 14,
				"text": value,
				"horizontal_align": "center",
			},)
		fields.append(value_field)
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
				"x": 5,
				"y": 2,
				"width": 168,
				"height": 14,
				"text": text,
				# "text_horizontal_align": "center",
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

def MakeLevelFilterButton():
	return {
		"name": "level_filter_button",
		"type": "button",
		"x": 135,
		"y": 23,
		"width": 24,
		"height": 18,
		"text": "v",
		"default_image": "d:/ymir work/ui/public/small_button_01.sub",
		"over_image": "d:/ymir work/ui/public/small_button_02.sub",
		"down_image": "d:/ymir work/ui/public/small_button_03.sub",
	}

def MakeFocusRangeButton():
	return {
		"name": "focus_range_button",
		"type": "button",
		"x": 135,
		"y": 43,
		"width": 24,
		"height": 18,
		"text": "v",
		"default_image": "d:/ymir work/ui/public/small_button_01.sub",
		"over_image": "d:/ymir work/ui/public/small_button_02.sub",
		"down_image": "d:/ymir work/ui/public/small_button_03.sub",
	}

def MakeFocusRangePanel():
	return {
		"name": "focus_range_panel",
		"type": "thinboard_circle",
		"x": 4,
		"y": 20,
		"width": 221,
		"height": 108,
		"children": (
			{"name": "focus_range_title", "type": "text", "x": 8, "y": 5, "text": "Alcance de foco"},
			{"name": "focus_range_close", "type": "button", "x": 180, "y": 3, "width": 22, "height": 18, "text": "x", "default_image": "d:/ymir work/ui/public/small_button_01.sub", "over_image": "d:/ymir work/ui/public/small_button_02.sub", "down_image": "d:/ymir work/ui/public/small_button_03.sub"},
			{"name": "focus_range_label", "type": "text", "x": 12, "y": 38, "width": 82, "height": 14, "text": "Raio de busca"},
			{"name": "focus_range_value", "type": "text", "x": 94, "y": 38, "width": 48, "height": 14, "text": "30 m", "horizontal_align": "center"},
			{"name": "focus_range_decrease", "type": "button", "x": 148, "y": 42, "width": 22, "height": 20, "text": "-", "default_image": "d:/ymir work/ui/public/small_button_01.sub", "over_image": "d:/ymir work/ui/public/small_button_02.sub", "down_image": "d:/ymir work/ui/public/small_button_03.sub"},
			{"name": "focus_range_increase", "type": "button", "x": 178, "y": 42, "width": 22, "height": 20, "text": "+", "default_image": "d:/ymir work/ui/public/small_button_01.sub", "over_image": "d:/ymir work/ui/public/small_button_02.sub", "down_image": "d:/ymir work/ui/public/small_button_03.sub"},
			{"name": "focus_range_hint", "type": "text", "x": 12, "y": 73, "width": 195, "height": 14, "text": "Alcance de 3 a 30 metros"},
		),
	}

def MakeLevelFilterPanel():
	return {
		"name": "level_filter_panel",
		"type": "thinboard_circle",
		"x": 4,
		"y": 20,
		"width": 221,
		"height": 108,
		"children": (
			{"name": "level_filter_title", "type": "text", "x": 8, "y": 5, "text": "Filtros de ataque"},
			{"name": "level_filter_close", "type": "button", "x": 180, "y": 3, "width": 22, "height": 18, "text": "x", "default_image": "d:/ymir work/ui/public/small_button_01.sub", "over_image": "d:/ymir work/ui/public/small_button_02.sub", "down_image": "d:/ymir work/ui/public/small_button_03.sub"},
			{"name": "level_below_label", "type": "text", "x": 12, "y": 30, "width": 70, "height": 14, "text": "Mínimo"},
			{"name": "level_below_value", "type": "text", "x": 82, "y": 30, "width": 36, "height": 14, "text": "-15", "horizontal_align": "center"},
			{"name": "level_below_decrease", "type": "button", "x": 102, "y": 27, "width": 22, "height": 18, "text": "-", "default_image": "d:/ymir work/ui/public/small_button_01.sub", "over_image": "d:/ymir work/ui/public/small_button_02.sub", "down_image": "d:/ymir work/ui/public/small_button_03.sub"},
			{"name": "level_below_increase", "type": "button", "x": 147, "y": 27, "width": 22, "height": 18, "text": "+", "default_image": "d:/ymir work/ui/public/small_button_01.sub", "over_image": "d:/ymir work/ui/public/small_button_02.sub", "down_image": "d:/ymir work/ui/public/small_button_03.sub"},
			{"name": "level_above_label", "type": "text", "x": 12, "y": 57, "width": 70, "height": 14, "text": "Máximo"},
			{"name": "level_above_value", "type": "text", "x": 82, "y": 57, "width": 36, "height": 14, "text": "+15", "horizontal_align": "center"},
			{"name": "level_above_decrease", "type": "button", "x": 102, "y": 54, "width": 22, "height": 18, "text": "-", "default_image": "d:/ymir work/ui/public/small_button_01.sub", "over_image": "d:/ymir work/ui/public/small_button_02.sub", "down_image": "d:/ymir work/ui/public/small_button_03.sub"},
			{"name": "level_above_increase", "type": "button", "x": 147, "y": 54, "width": 22, "height": 18, "text": "+", "default_image": "d:/ymir work/ui/public/small_button_01.sub", "over_image": "d:/ymir work/ui/public/small_button_02.sub", "down_image": "d:/ymir work/ui/public/small_button_03.sub"},
			{"name": "metins_only_label", "type": "text", "x": 12, "y": 82, "width": 130, "height": 14, "text": "Somente Metins"},
			{"name": "metins_only_state", "type": "button", "x": 151, "y": 79, "width": 54, "height": 18, "text": "Off", "default_image": "d:/ymir work/ui/public/small_button_01.sub", "over_image": "d:/ymir work/ui/public/small_button_02.sub", "down_image": "d:/ymir work/ui/public/small_button_03.sub"},
		),
	}

window = {
	"name": "AutoHunt",
	"x": 0,
	"y": 0,
	"width": 249,
	"height": 593,
	"style": ("movable", "float",),
	"align": "center",
	"children": (
		{
			"name": "board",
			"type": "board_with_titlebar",
			"x": 0,
			"y": 0,
			"width": 249,
			"height": 593,
			"title": "Auto-Hunt",
			"children": (
				{
					"name": "profile_panel",
					"type": "thinboard_circle",
					"x": 10,
					"y": 31,
					"width": 229,
					"height": 47,
					"children": (
						{"name": "profile_name_label", "type": "text", "x": 7, "y": 6, "width": 42, "height": 14, "text": "Nome"},
						{"name": "profile_name", "type": "editline", "x": 52, "y": 4, "width": 168, "height": 18, "input_limit": 16},
						{"name": "profile_list_label", "type": "text", "x": 7, "y": 29, "width": 42, "height": 14, "text": "Lista"},
					),
				},
				{
					"name": "skills_panel",
					"type": "thinboard_circle",
					"x": 10,
					"y": 83,
					"width": 229,
					"height": 132,
					"children": (
				{"name": "skills_title", "type": "text", "x": 8, "y": 5, "text": "Habilidades (recarga em segundos)"},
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
			),
		},
		{
			"name": "dragon_buffs_panel",
			"type": "thinboard_circle",
			"x": 10,
			"y": 217,
			"width": 229,
			"height": 72,
			"children": (
				{"name": "dragon_buffs_title", "type": "text", "x": 8, "y": 3, "text": "Buffs Perfect Master"},
				{"name": "dragon_blessing_icon", "type": "expanded_image", "x": 8, "y": 17, "x_scale": 0.5625, "y_scale": 0.5625, "image": "d:/ymir work/ui/skill/shaman/hosin_03.sub"},
				{"name": "dragon_blessing_label", "type": "text", "x": 33, "y": 19, "width": 126, "height": 14, "text": "Bênção"},
				{"name": "dragon_blessing_state", "type": "button", "x": 175, "y": 17, "width": 46, "height": 18, "text": "Off", "default_image": "d:/ymir work/ui/public/small_button_01.sub", "over_image": "d:/ymir work/ui/public/small_button_02.sub", "down_image": "d:/ymir work/ui/public/small_button_03.sub"},
				{"name": "dragon_reflect_icon", "type": "expanded_image", "x": 8, "y": 35, "x_scale": 0.5625, "y_scale": 0.5625, "image": "d:/ymir work/ui/skill/shaman/boho_03.sub"},
				{"name": "dragon_reflect_label", "type": "text", "x": 33, "y": 37, "width": 126, "height": 14, "text": "Poder Reflectivo"},
				{"name": "dragon_reflect_state", "type": "button", "x": 175, "y": 35, "width": 46, "height": 18, "text": "Off", "default_image": "d:/ymir work/ui/public/small_button_01.sub", "over_image": "d:/ymir work/ui/public/small_button_02.sub", "down_image": "d:/ymir work/ui/public/small_button_03.sub"},
				{"name": "dragon_help_icon", "type": "expanded_image", "x": 8, "y": 53, "x_scale": 0.5625, "y_scale": 0.5625, "image": "d:/ymir work/ui/skill/shaman/gicheon_03.sub"},
				{"name": "dragon_help_label", "type": "text", "x": 33, "y": 55, "width": 126, "height": 14, "text": "Ajuda do Dragão"},
				{"name": "dragon_help_state", "type": "button", "x": 175, "y": 53, "width": 46, "height": 18, "text": "Off", "default_image": "d:/ymir work/ui/public/small_button_01.sub", "over_image": "d:/ymir work/ui/public/small_button_02.sub", "down_image": "d:/ymir work/ui/public/small_button_03.sub"},
			),
		},
		{
			"name": "potions_panel",
			"type": "thinboard_circle",
			"x": 10,
			"y": 289,
			"width": 229,
			"height": 132,
			"children": (
				{"name": "potions_title", "type": "text", "x": 8, "y": 5, "text": "Poções (s / HP-SP %)"},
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
			"y": 426,
			"width": 229,
			"height": 132,
			"children": (
				{"name": "settings_title", "type": "text", "x": 8, "y": 5, "text": "Configurações"},
				MakeSettingRow("attack", "Atacar", 23),
				MakeStateButton("attack", 23),
				MakeLevelFilterButton(),
				MakeSettingRow("focus", "Focus", 43),
				MakeStateButton("focus", 43),
				MakeFocusRangeButton(),
				MakeSettingRow("potions", "Poções", 63),
				MakeStateButton("potions", 63),
				MakeSettingRow("skills", "Habilidades", 83),
				MakeStateButton("skills", 83),
				MakeSettingRow("resurrection", "Reviver", 103),
				MakeStateButton("resurrection", 103),
				MakeLevelFilterPanel(),
				MakeFocusRangePanel(),
			),
		},
		{
			"name": "save_button",
			"type": "button",
			"x": 11,
			"y": 565,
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
			"y": 565,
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
			"y": 565,
			"width": 70,
			"height": 21,
			"text": "Parar",
			"default_image": "d:/ymir work/ui/public/small_button_01.sub",
			"over_image": "d:/ymir work/ui/public/small_button_02.sub",
			"down_image": "d:/ymir work/ui/public/small_button_03.sub",
		},
	),
}
