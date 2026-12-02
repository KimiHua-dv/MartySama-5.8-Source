# -*- coding: utf-8 -*-
# Auto Hunt window and skill configuration.
import ui
import mouseModule
import player
import chat
import net
import constInfo
import skill
import item

MAX_SKILLS = 12
MAX_POTIONS = 12


class Window(ui.ScriptWindow):
	def __init__(self):
		ui.ScriptWindow.__init__(self)
		self.isLoaded = False
		self.isActive = False
		self.skillsEnabled = False
		self.potionsEnabled = False
		self.skillDict = {}
		self.skillCooldowns = {}
		self.potionDict = {}
		self.LoadWindow()

	def __del__(self):
		ui.ScriptWindow.__del__(self)

	def LoadWindow(self):
		if self.isLoaded:
			return

		loader = ui.PythonScriptLoader()
		loader.LoadScriptFile(self, "uiscript/autohunt.py")
		self.isLoaded = True

		self.board = self.GetChild("board")
		self.skillSlots = self.GetChild("skill_slots")
		self.potionSlots = self.GetChild("potion_slots")
		self.settingsPanel = self.GetChild("settings_panel")
		self.saveButton = self.GetChild("save_button")
		self.startButton = self.GetChild("start_button")
		self.stopButton = self.GetChild("stop_button")
		self.skillsStateButton = self.GetChild("skills_state")
		self.potionsStateButton = self.GetChild("potions_state")

		self.board.SetCloseEvent(ui.__mem_func__(self.Close))
		self.skillSlots.SetSelectEmptySlotEvent(
			ui.__mem_func__(self.SelectSkillSlot))
		self.skillSlots.SetSelectItemSlotEvent(
			ui.__mem_func__(self.ClearSkillSlot))
		self.skillSlots.SetUnselectItemSlotEvent(
			ui.__mem_func__(self.ClearSkillSlot))
		self.skillSlots.SetOverInItemEvent(
			ui.__mem_func__(self.OverInSkill))
		self.skillSlots.SetOverOutItemEvent(
			ui.__mem_func__(self.OverOut))
		self.potionSlots.SetSelectEmptySlotEvent(
			ui.__mem_func__(self.SelectPotionSlot))
		self.potionSlots.SetSelectItemSlotEvent(
			ui.__mem_func__(self.ClearPotionSlot))
		self.potionSlots.SetUnselectItemSlotEvent(
			ui.__mem_func__(self.ClearPotionSlot))
		self.potionSlots.SetOverInItemEvent(
			ui.__mem_func__(self.OverInPotion))
		self.potionSlots.SetOverOutItemEvent(
			ui.__mem_func__(self.OverOut))
		self.startButton.SetEvent(ui.__mem_func__(self.Start))
		self.stopButton.SetEvent(ui.__mem_func__(self.Stop))
		self.skillsStateButton.SetEvent(ui.__mem_func__(self.ToggleSkills))
		self.potionsStateButton.SetEvent(ui.__mem_func__(self.TogglePotions))
		self.RefreshSkills()
		self.RefreshPotions()

	@ui.WindowDestroy
	def Destroy(self):
		self.ClearDictionary()
		self.board = None
		self.skillSlots = None
		self.potionSlots = None
		self.settingsPanel = None
		self.saveButton = None
		self.startButton = None
		self.stopButton = None
		self.skillsStateButton = None
		self.potionsStateButton = None
		self.skillDict = {}
		self.skillCooldowns = {}
		self.potionDict = {}
		self.isLoaded = False

	def IsActive(self):
		return self.isActive

	def SetStatus(self, status):
		self.isActive = bool(int(status))

	def ToggleSkills(self):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar as opções.")
			return

		self.skillsEnabled = not self.skillsEnabled
		self.skillsStateButton.SetText(
			"On" if self.skillsEnabled else "Off")

	def TogglePotions(self):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar as opções.")
			return

		self.potionsEnabled = not self.potionsEnabled
		self.potionsStateButton.SetText(
			"On" if self.potionsEnabled else "Off")

	def RefreshSkills(self):
		if not self.skillSlots:
			return

		self.skillCooldowns = {}
		for uiSlot in xrange(MAX_SKILLS):
			self.skillSlots.ClearSlot(uiSlot)
			self.GetChild("skill_value_%d_text" % uiSlot).SetText("0s")

		for uiSlot, skillSlotNumber in self.skillDict.items():
			skillVnum = player.GetSkillIndex(skillSlotNumber)
			if skillVnum:
				cooldown = self.GetSkillCooldown(skillSlotNumber, skillVnum)
				self.skillCooldowns[uiSlot] = cooldown
				self.GetChild("skill_value_%d_text" % uiSlot).SetText(
					"%ds" % cooldown)
				self.skillSlots.SetSkillSlotNew(
					uiSlot,
					skillVnum,
					player.GetSkillGrade(skillSlotNumber),
					player.GetSkillLevel(skillSlotNumber))

		self.skillSlots.RefreshSlot()

	def GetSkillCooldown(self, skillSlotNumber, skillVnum):
		skillPower = player.GetSkillCurrentEfficientPercentage(skillSlotNumber)
		cooldown = skill.GetSkillCoolTime(skillVnum, skillPower)

		# Match the client native cooldown calculation, including casting speed.
		speed = 100 - player.GetStatus(player.CASTING_SPEED)
		if speed > 0:
			speed = 100 + speed
		elif speed < 0:
			speed = 10000 / (100 - speed)
		else:
			speed = 100

		return max(1, int(cooldown * speed / 100))

	def SelectSkillSlot(self, uiSlot):
		mouseController = mouseModule.mouseController
		if not mouseController.isAttached():
			return

		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar as skills.")
			mouseController.DeattachObject()
			return

		if mouseController.GetAttachedType() != player.SLOT_TYPE_SKILL:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Arraste uma skill da janela de habilidades para o slot.")
			mouseController.DeattachObject()
			return

		skillSlotNumber = mouseController.GetAttachedSlotNumber()
		skillVnum = player.GetSkillIndex(skillSlotNumber)
		if not skillVnum:
			mouseController.DeattachObject()
			return

		for existingSlot, existingSkillSlot in self.skillDict.items():
			if existingSkillSlot == skillSlotNumber and existingSlot != uiSlot:
				chat.AppendChat(chat.CHAT_TYPE_INFO,
					"Essa skill já está selecionada.")
				mouseController.DeattachObject()
				return

		self.skillDict[uiSlot] = skillSlotNumber
		self.skillsEnabled = True
		self.skillsStateButton.SetText("On")
		self.RefreshSkills()
		chat.AppendChat(chat.CHAT_TYPE_INFO,
			"Skill adicionada ao Auto Hunt.")
		mouseController.DeattachObject()

	def ClearSkillSlot(self, uiSlot):
		if self.isActive:
			return

		if uiSlot in self.skillDict:
			del self.skillDict[uiSlot]
			if not self.skillDict:
				self.skillsEnabled = False
				self.skillsStateButton.SetText("Off")
			self.RefreshSkills()

	def GetPotionDisplayValue(self, itemVnum, inventorySlot):
		item.SelectItem(itemVnum)
		itemType = item.GetItemType()
		subType = item.GetItemSubType()

		if itemType == item.ITEM_TYPE_BLEND:
			return "%ds" % max(0,
				player.GetItemMetinSocket(inventorySlot, 2))

		if itemType == item.ITEM_TYPE_USE and subType in (
			item.USE_POTION, item.USE_POTION_NODELAY):
			return "50"

		if subType == item.USE_ABILITY_UP:
			return "%ds" % max(0, item.GetValue(1))
		if subType == item.USE_POTION_CONTINUE:
			return "%ds" % max(0, item.GetValue(2))
		if subType == item.USE_AFFECT:
			return "%ds" % max(0, item.GetValue(3))
		if subType == item.USE_SPECIAL:
			return "1x"
		return "0"

	def RefreshPotions(self):
		if not self.potionSlots:
			return

		for uiSlot in xrange(MAX_POTIONS):
			self.potionSlots.ClearSlot(uiSlot)
			self.GetChild("potion_value_%d_text" % uiSlot).SetText("50")

		for uiSlot, inventorySlot in self.potionDict.items():
			itemVnum = player.GetItemIndex(inventorySlot)
			itemCount = player.GetItemCount(inventorySlot)
			if itemVnum > 0 and itemCount > 0:
				self.potionSlots.SetItemSlot(uiSlot, itemVnum, itemCount)
				self.GetChild("potion_value_%d_text" % uiSlot).SetText(
					self.GetPotionDisplayValue(itemVnum, inventorySlot))

		self.potionSlots.RefreshSlot()

	def SelectPotionSlot(self, uiSlot):
		mouseController = mouseModule.mouseController
		if not mouseController.isAttached():
			return

		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar os itens.")
			mouseController.DeattachObject()
			return

		if mouseController.GetAttachedType() != player.SLOT_TYPE_INVENTORY:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Arraste um item da mochila para o slot de poções.")
			mouseController.DeattachObject()
			return

		inventorySlot = mouseController.GetAttachedSlotNumber()
		itemVnum = player.GetItemIndex(inventorySlot)
		itemCount = player.GetItemCount(inventorySlot)
		if itemVnum <= 0 or itemCount <= 0:
			mouseController.DeattachObject()
			return

		item.SelectItem(itemVnum)
		itemType = item.GetItemType()
		subType = item.GetItemSubType()
		allowed = itemType == item.ITEM_TYPE_BLEND
		allowed = allowed or (itemType == item.ITEM_TYPE_USE and subType in (
			item.USE_POTION, item.USE_POTION_NODELAY,
			item.USE_POTION_CONTINUE, item.USE_ABILITY_UP,
			item.USE_AFFECT, item.USE_SPECIAL))
		allowed = allowed or (itemType == item.ITEM_TYPE_UNIQUE and
			subType in (item.USE_ABILITY_UP, item.USE_SPECIAL))
		if not allowed:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Esse item não pode ser usado pelo Auto Hunt.")
			mouseController.DeattachObject()
			return

		self.potionDict[uiSlot] = inventorySlot
		self.potionsEnabled = True
		self.potionsStateButton.SetText("On")
		self.RefreshPotions()
		chat.AppendChat(chat.CHAT_TYPE_INFO,
			"Item adicionado ao Auto Hunt.")
		mouseController.DeattachObject()

	def ClearPotionSlot(self, uiSlot):
		if self.isActive:
			return

		if uiSlot in self.potionDict:
			del self.potionDict[uiSlot]
			if not self.potionDict:
				self.potionsEnabled = False
				self.potionsStateButton.SetText("Off")
			self.RefreshPotions()

	def Start(self):
		if self.isActive:
			return

		# Start creates the server-side CAutoHunt instance; configure it immediately
		# afterward, before its next one-second processing pulse.
		net.SendChatPacket("/auto_hunt start")
		net.SendChatPacket("/auto_hunt clear")
		if self.skillsEnabled:
			for uiSlot in sorted(self.skillDict.keys()):
				skillSlotNumber = self.skillDict[uiSlot]
				skillVnum = player.GetSkillIndex(skillSlotNumber)
				if skillVnum:
					net.SendChatPacket("/auto_hunt skill %d" % skillVnum)
		if self.potionsEnabled:
			for uiSlot in sorted(self.potionDict.keys()):
				inventorySlot = self.potionDict[uiSlot]
				if player.GetItemIndex(inventorySlot) > 0:
					net.SendChatPacket("/auto_hunt item %d %d" %
						(inventorySlot, uiSlot))

	def Stop(self):
		net.SendChatPacket("/auto_hunt stop")

	def OverInSkill(self, uiSlot):
		if uiSlot not in self.skillDict:
			return

		skillSlotNumber = self.skillDict[uiSlot]
		interface = constInfo.GetInterfaceInstance()
		if interface and interface.tooltipSkill:
			interface.tooltipSkill.SetSkillNew(
				skillSlotNumber,
				player.GetSkillIndex(skillSlotNumber),
				player.GetSkillGrade(skillSlotNumber),
				player.GetSkillLevel(skillSlotNumber))

	def OverInPotion(self, uiSlot):
		if uiSlot not in self.potionDict:
			return

		itemVnum = player.GetItemIndex(self.potionDict[uiSlot])
		if itemVnum <= 0:
			return

		interface = constInfo.GetInterfaceInstance()
		if interface and interface.tooltipItem:
			interface.tooltipItem.SetItemToolTip(itemVnum)

	def OverOut(self):
		interface = constInfo.GetInterfaceInstance()
		if interface:
			if interface.tooltipItem:
				interface.tooltipItem.HideToolTip()
			if interface.tooltipSkill:
				interface.tooltipSkill.HideToolTip()

	def Open(self):
		self.RefreshSkills()
		self.RefreshPotions()
		self.Show()
		self.SetTop()

	def Close(self):
		self.Hide()

	def OnPressEscapeKey(self):
		self.Close()
		return True
