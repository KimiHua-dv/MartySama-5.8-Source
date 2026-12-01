# -*- coding: utf-8 -*-
# Auto Hunt interface adapted from the supplied AutoHunt V2 UI.
# Target selection and hunt decisions remain server-side.
import ui
import app
import mouseModule
import player
import item
import chat
import net
import constInfo

IMG_DIR = "auto_hunt/"
MAX_SKILLS = 6

class Window(ui.BoardWithTitleBar):
	def __init__(self):
		ui.BoardWithTitleBar.__init__(self)
		self.children = {}
		self.skillDict = {}
		self.potionCell = -1
		self.active = False
		self.__LoadWindow()

	def __LoadWindow(self):
		self.AddFlag("float")
		self.AddFlag("movable")
		self.SetTitleName("Auto Hunt")
		self.SetCloseEvent(self.Close)
		bg = CreateWindow(ui.ImageBox(), self, (8, 29), IMG_DIR + "bg.tga")
		bg.AddFlag("attach")
		self.children["bg"] = bg

		# SlotWindow precisa de uma área própria para receber eventos do mouse.
		skillSlot = CreateWindow(ui.SlotWindow(), bg, (10, 31), "", "",
			(MAX_SKILLS * 35, 32))
		skillSlot.SetSelectEmptySlotEvent(ui.__mem_func__(self.SelectSkillSlot))
		skillSlot.SetSelectItemSlotEvent(ui.__mem_func__(self.ClearSkillSlot))
		skillSlot.SetUnselectItemSlotEvent(ui.__mem_func__(self.ClearSkillSlot))
		skillSlot.SetUseSlotEvent(ui.__mem_func__(self.ClearSkillSlot))
		for i in xrange(MAX_SKILLS):
			skillSlot.AppendSlot(i, i * 35, 0, 32, 32)
		skillSlot.SetOverInItemEvent(ui.__mem_func__(self.OverInSkill))
		skillSlot.SetOverOutItemEvent(ui.__mem_func__(self.OverOut))
		self.children["skillSlot"] = skillSlot
		CreateWindow(ui.TextLine(), bg, (bg.GetWidth() / 2, 9), "Skills ofensivas", "horizontal:center")

		potionSlot = CreateWindow(ui.SlotWindow(), bg, (20, 99), "", "", (32, 32))
		potionSlot.AppendSlot(0, 0, 0, 32, 32)
		potionSlot.SetSelectEmptySlotEvent(ui.__mem_func__(self.SelectPotionSlot))
		potionSlot.SetSelectItemSlotEvent(ui.__mem_func__(self.ClearPotionSlot))
		potionSlot.SetUseSlotEvent(ui.__mem_func__(self.ClearPotionSlot))
		self.children["potionSlot"] = potionSlot
		self.children["potionIcon"] = None
		CreateWindow(ui.TextLine(), bg, (60, 105), "Arraste uma poção comum de HP/SP")

		resetBtn = CreateWindow(ui.Button(), bg, (205, 6))
		resetBtn.SetUpVisual(IMG_DIR + "reset_0.tga")
		resetBtn.SetOverVisual(IMG_DIR + "reset_1.tga")
		resetBtn.SetDownVisual(IMG_DIR + "reset_2.tga")
		resetBtn.SetEvent(self.Reset)
		resetBtn.SetToolTipText("Limpar seleção")
		self.children["resetBtn"] = resetBtn

		startBtn = CreateWindow(ui.RadioButton(), bg, (45, 151))
		startBtn.SetUpVisual("d:/ymir work/ui/public/large_button_01.sub")
		startBtn.SetOverVisual("d:/ymir work/ui/public/large_button_02.sub")
		startBtn.SetDownVisual("d:/ymir work/ui/public/large_button_03.sub")
		startBtn.SetEvent(self.Start)
		startBtn.SetText("Iniciar")
		self.children["startBtn"] = startBtn

		stopBtn = CreateWindow(ui.RadioButton(), bg, (135, 151))
		stopBtn.SetUpVisual("d:/ymir work/ui/public/large_button_01.sub")
		stopBtn.SetOverVisual("d:/ymir work/ui/public/large_button_02.sub")
		stopBtn.SetDownVisual("d:/ymir work/ui/public/large_button_03.sub")
		stopBtn.SetEvent(self.Stop)
		stopBtn.SetText("Parar")
		self.children["stopBtn"] = stopBtn

		self.SetSize(16 + bg.GetWidth(), 38 + bg.GetHeight())
		self.SetCenterPosition()
		self.Refresh()

	def IsActive(self):
		return self.active

	def SetStatus(self, status):
		self.active = bool(int(status))
		self.Refresh()

	def Refresh(self):
		slot = self.children.get("skillSlot")
		if slot:
			for uiSlot in xrange(MAX_SKILLS):
				slot.ClearSlot(uiSlot)
			for uiSlot, skillSlotNumber in self.skillDict.items():
				if skillSlotNumber < 0:
					continue
				skillIndex = player.GetSkillIndex(skillSlotNumber)
				if skillIndex:
					slot.SetSkillSlotNew(uiSlot, skillIndex, player.GetSkillGrade(skillSlotNumber), player.GetSkillLevel(skillSlotNumber))
			slot.RefreshSlot()
		if self.active:
			self.children["startBtn"].Down()
			self.children["stopBtn"].SetUp()
		else:
			self.children["startBtn"].SetUp()
			self.children["stopBtn"].Down()

	def Start(self):
		if self.active:
			return
		net.SendChatPacket("/auto_hunt start")
		net.SendChatPacket("/auto_hunt clear")
		for uiSlot in sorted(self.skillDict.keys()):
			skillSlotNumber = self.skillDict[uiSlot]
			if skillSlotNumber < 0:
				continue
			skillVnum = player.GetSkillIndex(skillSlotNumber)
			if skillVnum:
				net.SendChatPacket("/auto_hunt skill %d" % skillVnum)
		if self.potionCell >= 0:
			net.SendChatPacket("/auto_hunt item %d" % self.potionCell)

	def Stop(self):
		if self.active:
			net.SendChatPacket("/auto_hunt stop")

	def Reset(self):
		if self.active:
			chat.AppendChat(chat.CHAT_TYPE_INFO, "Pare o Auto Hunt antes de alterar as seleções.")
			return
		self.skillDict = {}
		self.potionCell = -1
		if self.children["potionIcon"]:
			self.children["potionIcon"].Hide()
			self.children["potionIcon"] = None
		self.children["potionSlot"].ClearSlot(0)
		self.children["potionSlot"].RefreshSlot()
		self.Refresh()

	def SelectSkillSlot(self, uiSlot):
		if self.active:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar as skills.")
			mouseModule.mouseController.DeattachObject()
			return
		if not mouseModule.mouseController.isAttached():
			return
		if mouseModule.mouseController.GetAttachedType() == player.SLOT_TYPE_SKILL:
			skillSlotNumber = mouseModule.mouseController.GetAttachedSlotNumber()
			if player.GetSkillIndex(skillSlotNumber):
				self.skillDict[uiSlot] = skillSlotNumber
				chat.AppendChat(chat.CHAT_TYPE_INFO, "Skill adicionada ao Auto Hunt.")
			self.Refresh()
		else:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Arraste uma skill da janela de habilidades para este slot.")
		mouseModule.mouseController.DeattachObject()

	def ClearSkillSlot(self, uiSlot):
		if not self.active:
			self.skillDict.pop(uiSlot, None)
			self.Refresh()

	def SelectPotionSlot(self, uiSlot):
		if self.active:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar a poção.")
			mouseModule.mouseController.DeattachObject()
			return
		if not mouseModule.mouseController.isAttached():
			return
		if mouseModule.mouseController.GetAttachedType() != player.SLOT_TYPE_INVENTORY:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Arraste uma poção do inventário para este slot.")
			mouseModule.mouseController.DeattachObject()
			return
		cell = mouseModule.mouseController.GetAttachedSlotNumber()
		vnum = mouseModule.mouseController.GetAttachedItemIndex()
		if vnum:
			self.potionCell = cell
			item.SelectItem(vnum)
			iconPath = item.GetIconImageFileName()
			if self.children["potionIcon"]:
				self.children["potionIcon"].Hide()
			icon = CreateWindow(ui.ImageBox(), self.children["bg"],
				(20, 99), iconPath)
			icon.SetEvent(self.ClickPotionIcon, "mouse_click", 0)
			icon.SAFE_SetStringEvent("MOUSE_OVER_IN", self.OverInItem, vnum)
			icon.SAFE_SetStringEvent("MOUSE_OVER_OUT", self.OverOut)
			self.children["potionIcon"] = icon
			chat.AppendChat(chat.CHAT_TYPE_INFO, "Poção adicionada ao Auto Hunt.")
		mouseModule.mouseController.DeattachObject()

	def ClearPotionSlot(self, uiSlot):
		if not self.active:
			self.potionCell = -1
			if self.children["potionIcon"]:
				self.children["potionIcon"].Hide()
				self.children["potionIcon"] = None

	def ClickPotionIcon(self, emptyArg, uiSlot):
		self.ClearPotionSlot(uiSlot)

	def OverInSkill(self, uiSlot):
		if uiSlot not in self.skillDict:
			return
		skillSlotNumber = self.skillDict[uiSlot]
		interface = constInfo.GetInterfaceInstance()
		if interface and interface.tooltipSkill:
			interface.tooltipSkill.SetSkillNew(skillSlotNumber, player.GetSkillIndex(skillSlotNumber), player.GetSkillGrade(skillSlotNumber), player.GetSkillLevel(skillSlotNumber))

	def OverOut(self):
		interface = constInfo.GetInterfaceInstance()
		if interface:
			if interface.tooltipItem:
				interface.tooltipItem.HideToolTip()
			if interface.tooltipSkill:
				interface.tooltipSkill.HideToolTip()

	def OverInItem(self, vnum):
		interface = constInfo.GetInterfaceInstance()
		if interface and interface.tooltipItem:
			interface.tooltipItem.SetItemToolTip(vnum)

	def Open(self):
		self.Refresh()
		self.Show()
		self.SetTop()

	def Close(self):
		self.Hide()

	def OnPressEscapeKey(self):
		self.Close()
		return True

def CreateWindow(window, parent, position, text="", align="", size=(-1, -1)):
	window.SetParent(parent)
	window.SetPosition(*position)
	if size != (-1, -1):
		window.SetSize(*size)
	if align == "horizontal:center":
		if isinstance(window, ui.TextLine):
			window.SetHorizontalAlignCenter()
		else:
			window.SetWindowHorizontalAlignCenter()
	if text:
		if isinstance(window, ui.TextLine):
			window.SetText(text)
		elif isinstance(window, ui.ImageBox):
			window.LoadImage(text)
	window.Show()
	return window
