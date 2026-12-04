# -*- coding: utf-8 -*-
#auto_hunt: Auto Hunt window, target filters, skills, items, and Focus controls.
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
MAX_PROFILES = 10

def EncodeProfileName(name):
	return "".join("%02x" % ord(character) for character in name)

def DecodeProfileName(encodedName):
	if len(encodedName) % 2:
		raise ValueError("invalid profile name")
	name = []
	for offset in xrange(0, len(encodedName), 2):
		name.append(chr(int(encodedName[offset:offset + 2], 16)))
	return "".join(name)


class Window(ui.ScriptWindow):
	def __init__(self):
		ui.ScriptWindow.__init__(self)
		self.isLoaded = False
		self.isActive = False
		self.skillsEnabled = False
		self.dragonBuffMask = 0
		self.potionsEnabled = False
		self.attackFilterEnabled = False
		self.metinsOnly = False
		self.focusEnabled = False
		self.focusRangeMeters = 30
		self.resurrectionEnabled = False
		self.skillDict = {}
		self.serverSkillVnums = {}
		self.skillCooldowns = {}
		self.skillRestoreTick = 0
		self.potionDict = {}
		self.potionValues = {}
		self.selectedProfile = 0
		self.profileSavedMask = 0
		self.profileNames = {}
		self.profileCombo = None
		self.potionRefreshTick = 0
		self.potionSlotState = {}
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
		self.profileNameEdit = self.GetChild("profile_name")
		self.startButton = self.GetChild("start_button")
		self.stopButton = self.GetChild("stop_button")
		self.skillsStateButton = self.GetChild("skills_state")
		self.dragonBuffButtons = [
			self.GetChild("dragon_blessing_state"),
			self.GetChild("dragon_reflect_state"),
			self.GetChild("dragon_help_state")]
		self.potionsStateButton = self.GetChild("potions_state")
		self.attackStateButton = self.GetChild("attack_state")
		self.levelFilterButton = self.GetChild("level_filter_button")
		self.levelFilterPanel = self.GetChild("level_filter_panel")
		self.levelBelowValue = self.GetChild("level_below_value")
		self.levelAboveValue = self.GetChild("level_above_value")
		self.metinsOnlyStateButton = self.GetChild("metins_only_state")
		self.focusStateButton = self.GetChild("focus_state")
		self.focusRangeButton = self.GetChild("focus_range_button")
		self.focusRangePanel = self.GetChild("focus_range_panel")
		self.focusRangeValue = self.GetChild("focus_range_value")
		self.resurrectionStateButton = self.GetChild("resurrection_state")
		self.minLevelOffset = -15
		self.maxLevelOffset = 15
		for uiSlot in xrange(MAX_SKILLS):
			cooldownField = self.GetChild("skill_value_%d_text" % uiSlot)
			cooldownField.SetNumberMode()
			cooldownField.SetMax(4)
			cooldownField.OnIMEReturn = ui.__mem_func__(
				self.CommitSkillCooldowns)
		for uiSlot in xrange(MAX_POTIONS):
			valueField = self.GetChild("potion_value_%d_text" % uiSlot)
			valueField.SetNumberMode()
			valueField.SetMax(4)
			valueField.OnIMEReturn = ui.__mem_func__(
				self.CommitPotionValues)

		self.board.SetCloseEvent(ui.__mem_func__(self.Close))
		self.profileCombo = ui.ComboBox()
		self.profileCombo.SetParent(self.board)
		self.profileNameEdit.SetMax(16)
		self.profileCombo.SetPosition(56, 56)
		self.profileCombo.SetSize(164, 19)
		self.profileCombo.SetEvent(ui.__mem_func__(self.SelectProfile))
		self.profileCombo.InsertItem(-1, "+ Nova configuração")
		self.profileCombo.SetCurrentItem("+ Nova configuração")
		self.profileCombo.Show()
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
		self.saveButton.SetEvent(ui.__mem_func__(self.Save))
		self.skillsStateButton.SetEvent(ui.__mem_func__(self.ToggleSkills))
		for buffIndex, button in enumerate(self.dragonBuffButtons):
			button.SetEvent(ui.__mem_func__(self.ToggleDragonBuff), buffIndex)
		self.RefreshDragonBuffButtons()
		self.potionsStateButton.SetEvent(ui.__mem_func__(self.TogglePotions))
		self.attackStateButton.SetEvent(ui.__mem_func__(self.ToggleAttackFilter))
		self.attackStateButton.SetText("Off")
		self.levelFilterButton.SetEvent(ui.__mem_func__(self.ToggleLevelFilter))
		self.GetChild("level_filter_close").SetEvent(
			ui.__mem_func__(self.ToggleLevelFilter))
		self.GetChild("level_below_decrease").SetEvent(
			ui.__mem_func__(self.ChangeMinLevelOffset), -5)
		self.GetChild("level_below_increase").SetEvent(
			ui.__mem_func__(self.ChangeMinLevelOffset), 5)
		self.GetChild("level_above_decrease").SetEvent(
			ui.__mem_func__(self.ChangeMaxLevelOffset), -5)
		self.GetChild("level_above_increase").SetEvent(
			ui.__mem_func__(self.ChangeMaxLevelOffset), 5)
		self.metinsOnlyStateButton.SetEvent(
			ui.__mem_func__(self.ToggleMetinsOnly))
		self.metinsOnlyStateButton.SetText("Off")
		self.focusStateButton.SetEvent(ui.__mem_func__(self.ToggleFocus))
		self.focusStateButton.SetText("Off")
		self.resurrectionStateButton.SetEvent(
			ui.__mem_func__(self.ToggleResurrection))
		self.resurrectionStateButton.SetText("Off")
		self.focusRangeButton.SetEvent(ui.__mem_func__(self.ToggleFocusRangePanel))
		self.GetChild("focus_range_close").SetEvent(
			ui.__mem_func__(self.ToggleFocusRangePanel))
		self.GetChild("focus_range_decrease").SetEvent(
			ui.__mem_func__(self.ChangeFocusRange), -1)
		self.GetChild("focus_range_increase").SetEvent(
			ui.__mem_func__(self.ChangeFocusRange), 1)
		self.levelFilterPanel.Hide()
		self.focusRangePanel.Hide()
		self.RefreshLevelFilter()
		self.RefreshFocusRange()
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
		self.profileNameEdit = None
		self.profileCombo = None
		self.startButton = None
		self.stopButton = None
		self.skillsStateButton = None
		self.potionsStateButton = None
		self.attackStateButton = None
		self.metinsOnlyStateButton = None
		self.focusStateButton = None
		self.focusRangeButton = None
		self.focusRangePanel = None
		self.focusRangeValue = None
		self.resurrectionStateButton = None
		self.skillDict = {}
		self.serverSkillVnums = {}
		self.skillCooldowns = {}
		self.potionDict = {}
		self.potionValues = {}
		self.potionSlotState = {}
		self.isLoaded = False

	def IsActive(self):
		return self.isActive

	def SetStatus(self, status):
		self.isActive = bool(int(status))
		player.SetAutoHuntFocus(self.isActive and self.focusEnabled,
			self.focusRangeMeters)

	def SetProfiles(self, currentProfile, savedMask, *profileNameHex):
		currentProfile = max(0, min(MAX_PROFILES - 1, int(currentProfile)))
		self.profileSavedMask = int(savedMask)
		self.profileNames = {}
		for profileIndex in xrange(min(MAX_PROFILES, len(profileNameHex))):
			encodedName = profileNameHex[profileIndex]
			if encodedName and encodedName != "-":
				try:
					self.profileNames[profileIndex] = DecodeProfileName(
						encodedName)
				except (TypeError, ValueError):
					pass
		if not self.profileCombo:
			return

		self.profileCombo.ClearItem()
		for profileIndex in xrange(MAX_PROFILES):
			if self.profileSavedMask & (1 << profileIndex):
				label = self.profileNames.get(profileIndex,
					"Perfil %d" % (profileIndex + 1))
				self.profileCombo.InsertItem(profileIndex, label)
		self.profileCombo.InsertItem(-1, "+ Nova configuração")
		self.profileCombo.Show()
		if self.profileSavedMask & (1 << currentProfile):
			self.selectedProfile = currentProfile
			label = self.profileNames.get(currentProfile,
				"Perfil %d" % (currentProfile + 1))
			self.profileNameEdit.SetText(label)
			self.profileCombo.SetCurrentItem(label)
		else:
			self.selectedProfile = -1
			self.profileNameEdit.SetText("")
			self.profileCombo.SetCurrentItem("+ Nova configuração")

	def SelectProfile(self, profileIndex):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de carregar outro perfil.")
			return
		profileIndex = int(profileIndex)
		if profileIndex < 0:
			self.selectedProfile = -1
			self.profileNameEdit.SetText("")
			self.profileCombo.SetCurrentItem("+ Nova configuração")
			return
		self.selectedProfile = max(0, min(MAX_PROFILES - 1, profileIndex))
		profileName = self.profileNames.get(self.selectedProfile,
			"Perfil %d" % (self.selectedProfile + 1))
		self.profileNameEdit.SetText(profileName)
		self.profileCombo.SetCurrentItem(profileName)
		net.SendChatPacket("/auto_hunt profile load %d" %
			(self.selectedProfile + 1))

	def SetServerConfiguration(self, *args):
		try:
			values = [int(value) for value in args]
		except (TypeError, ValueError):
			return
		if len(values) not in (34, 46, 58, 59):
			return

		self.isActive = bool(values[0])
		self.skillsEnabled = bool(values[1])
		self.potionsEnabled = bool(values[2])
		self.attackFilterEnabled = bool(values[3])
		self.metinsOnly = bool(values[4])
		self.minLevelOffset = max(-100, min(0, values[5]))
		self.maxLevelOffset = max(0, min(100, values[6]))
		self.focusEnabled = bool(values[7])
		self.focusRangeMeters = max(3, min(30, values[8]))
		self.resurrectionEnabled = bool(values[9])
		self.dragonBuffMask = (values[58] & 7) if len(values) >= 59 else 0

		self.skillDict = {}
		self.serverSkillVnums = {}
		self.skillCooldowns = {}
		for uiSlot, skillVnum in enumerate(values[10:22]):
			if skillVnum <= 0:
				continue
			self.serverSkillVnums[uiSlot] = skillVnum
			if len(values) >= 46 and values[22 + uiSlot] > 0:
				self.skillCooldowns[uiSlot] = max(
					1, min(3600, values[22 + uiSlot]))
			try:
				skillSlot = player.GetSkillSlotIndex(skillVnum)
			except Exception:
				continue
			self.skillDict[uiSlot] = skillSlot

		self.potionDict = {}
		itemValues = values[34:46] if len(values) >= 46 else values[22:34]
		for uiSlot, savedCell in enumerate(itemValues):
			if savedCell > 0:
				self.potionDict[uiSlot] = savedCell - 1
		self.potionValues = {}
		if len(values) >= 58:
			for uiSlot, value in enumerate(values[46:58]):
				if uiSlot not in self.potionDict:
					continue
				inventorySlot = self.potionDict[uiSlot]
				itemVnum = player.GetItemIndex(inventorySlot)
				if itemVnum <= 0:
					continue
				if value > 0:
					self.potionValues[uiSlot] = value

		self.skillsStateButton.SetText("On" if self.skillsEnabled else "Off")
		self.RefreshDragonBuffButtons()
		self.potionsStateButton.SetText("On" if self.potionsEnabled else "Off")
		self.attackStateButton.SetText("On" if self.attackFilterEnabled else "Off")
		self.metinsOnlyStateButton.SetText("On" if self.metinsOnly else "Off")
		self.focusStateButton.SetText("On" if self.focusEnabled else "Off")
		self.resurrectionStateButton.SetText(
			"On" if self.resurrectionEnabled else "Off")
		self.RefreshLevelFilter()
		self.RefreshFocusRange()
		self.RefreshSkills()
		self.RefreshPotions()
		player.SetAutoHuntFocus(self.isActive and self.focusEnabled,
			self.focusRangeMeters)

	def CommitSkillCooldowns(self):
		for uiSlot, skillSlotNumber in self.skillDict.items():
			field = self.GetChild("skill_value_%d_text" % uiSlot)
			try:
				cooldown = int(field.GetText())
			except (TypeError, ValueError):
				cooldown = self.skillCooldowns.get(
					uiSlot, self.GetSkillCooldown(skillSlotNumber,
						player.GetSkillIndex(skillSlotNumber)))
			cooldown = max(1, min(3600, cooldown))
			self.skillCooldowns[uiSlot] = cooldown
			field.SetText(str(cooldown))

	def GetPotionValueLimit(self, itemVnum):
		item.SelectItem(itemVnum)
		if item.GetItemType() == item.ITEM_TYPE_USE and item.GetItemSubType() in (
			item.USE_POTION, item.USE_POTION_NODELAY):
			return 100
		return 3600

	def CommitPotionValues(self):
		removedSlots = []
		for uiSlot, inventorySlot in list(self.potionDict.items()):
			itemVnum = player.GetItemIndex(inventorySlot)
			if itemVnum <= 0:
				continue
			field = self.GetChild("potion_value_%d_text" % uiSlot)
			try:
				value = max(0, int(field.GetText()))
			except (TypeError, ValueError):
				value = self.potionValues.get(uiSlot, 50)
			if value == 0:
				self.potionDict.pop(uiSlot, None)
				self.potionValues.pop(uiSlot, None)
				self.potionSlotState.pop(uiSlot, None)
				net.SendChatPacket("/auto_hunt item_clear %d" % uiSlot)
				removedSlots.append(uiSlot)
				continue
			value = max(1, min(self.GetPotionValueLimit(itemVnum), value))
			self.potionValues[uiSlot] = value
			field.SetText(str(value))
		if removedSlots:
			self.RefreshPotions()

	def ToggleSkills(self):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar as opções.")
			return

		self.skillsEnabled = not self.skillsEnabled
		self.skillsStateButton.SetText(
			"On" if self.skillsEnabled else "Off")

	def RefreshDragonBuffButtons(self):
		for buffIndex, button in enumerate(self.dragonBuffButtons):
			button.SetText("On" if self.dragonBuffMask & (1 << buffIndex) else "Off")

	def ToggleDragonBuff(self, buffIndex):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar os buffs.")
			return
		self.dragonBuffMask ^= 1 << buffIndex
		self.RefreshDragonBuffButtons()

	def TogglePotions(self):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar as opções.")
			return

		self.potionsEnabled = not self.potionsEnabled
		self.potionsStateButton.SetText(
			"On" if self.potionsEnabled else "Off")

	def ToggleAttackFilter(self):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar o filtro de ataque.")
			return

		self.attackFilterEnabled = not self.attackFilterEnabled
		self.attackStateButton.SetText(
			"On" if self.attackFilterEnabled else "Off")

	def ToggleMetinsOnly(self):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar os alvos.")
			return

		self.metinsOnly = not self.metinsOnly
		self.metinsOnlyStateButton.SetText(
			"On" if self.metinsOnly else "Off")

	def ToggleLevelFilter(self):
		if self.levelFilterPanel.IsShow():
			self.levelFilterPanel.Hide()
		else:
			self.focusRangePanel.Hide()
			self.RefreshLevelFilter()
			self.levelFilterPanel.Show()
			self.levelFilterPanel.SetTop()

	def ToggleFocusRangePanel(self):
		if self.focusRangePanel.IsShow():
			self.focusRangePanel.Hide()
		else:
			self.levelFilterPanel.Hide()
			self.RefreshFocusRange()
			self.focusRangePanel.Show()
			self.focusRangePanel.SetTop()

	def ToggleFocus(self):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar o foco.")
			return
		self.focusEnabled = not self.focusEnabled
		self.focusStateButton.SetText("On" if self.focusEnabled else "Off")
		player.SetAutoHuntFocus(self.focusEnabled, self.focusRangeMeters)

	def ToggleResurrection(self):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar as opções.")
			return

		self.resurrectionEnabled = not self.resurrectionEnabled
		self.resurrectionStateButton.SetText(
			"On" if self.resurrectionEnabled else "Off")

	def RefreshFocusRange(self):
		self.focusRangeValue.SetText("%d m" % self.focusRangeMeters)

	def ChangeFocusRange(self, delta):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar o alcance.")
			return
		self.focusRangeMeters = max(3, min(30, self.focusRangeMeters + delta))
		self.RefreshFocusRange()
		player.SetAutoHuntFocus(self.focusEnabled, self.focusRangeMeters)

	def RefreshLevelFilter(self):
		self.levelBelowValue.SetText(str(self.minLevelOffset))
		self.levelAboveValue.SetText("+%d" % self.maxLevelOffset)

	def ChangeMinLevelOffset(self, delta):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar o filtro.")
			return
		self.minLevelOffset = max(-100, min(0, self.minLevelOffset + delta))
		self.RefreshLevelFilter()

	def ChangeMaxLevelOffset(self, delta):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de alterar o filtro.")
			return
		self.maxLevelOffset = max(0, min(100, self.maxLevelOffset + delta))
		self.RefreshLevelFilter()

	def RefreshSkills(self):
		if not self.skillSlots:
			return
		self.ResolveServerSkillSlots()

		for uiSlot in xrange(MAX_SKILLS):
			self.skillSlots.ClearSlot(uiSlot)
			self.GetChild("skill_value_%d_text" % uiSlot).SetText("0")

		for uiSlot, skillSlotNumber in self.skillDict.items():
			skillVnum = player.GetSkillIndex(skillSlotNumber)
			if skillVnum:
				cooldown = self.skillCooldowns.get(
					uiSlot, self.GetSkillCooldown(skillSlotNumber, skillVnum))
				cooldown = max(1, min(3600, int(cooldown)))
				self.skillCooldowns[uiSlot] = cooldown
				self.GetChild("skill_value_%d_text" % uiSlot).SetText(
					str(cooldown))
				self.skillSlots.SetSkillSlotNew(
					uiSlot,
					skillVnum,
					player.GetSkillGrade(skillSlotNumber),
					player.GetSkillLevel(skillSlotNumber))

		self.skillSlots.RefreshSlot()

	def ResolveServerSkillSlots(self):
		for uiSlot, skillVnum in self.serverSkillVnums.items():
			if uiSlot in self.skillDict:
				continue
			try:
				self.skillDict[uiSlot] = player.GetSkillSlotIndex(skillVnum)
			except Exception:
				continue

	def OnUpdate(self):
		self.potionRefreshTick += 1
		if self.potionRefreshTick >= 15:
			self.potionRefreshTick = 0
			self.RefreshPotionInventoryState()

		if self.serverSkillVnums:
			self.skillRestoreTick += 1
			if self.skillRestoreTick >= 30:
				self.skillRestoreTick = 0
				oldCount = len(self.skillDict)
				self.ResolveServerSkillSlots()
				if len(self.skillDict) != oldCount:
					self.RefreshSkills()

	def RefreshPotionInventoryState(self):
		changed = False
		for uiSlot, inventorySlot in list(self.potionDict.items()):
			itemVnum = player.GetItemIndex(inventorySlot)
			itemCount = player.GetItemCount(inventorySlot)
			if itemVnum <= 0 or itemCount <= 0:
				del self.potionDict[uiSlot]
				self.potionValues.pop(uiSlot, None)
				self.potionSlotState.pop(uiSlot, None)
				net.SendChatPacket("/auto_hunt item_clear %d" % uiSlot)
				changed = True
				continue
			state = (itemVnum, itemCount)
			if self.potionSlotState.get(uiSlot) != state:
				self.potionSlotState[uiSlot] = state
				changed = True
		if changed:
			self.RefreshPotions()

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

		self.CommitSkillCooldowns()
		self.skillDict[uiSlot] = skillSlotNumber
		self.serverSkillVnums[uiSlot] = skillVnum
		self.skillCooldowns[uiSlot] = self.GetSkillCooldown(
			skillSlotNumber, skillVnum)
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
			self.CommitSkillCooldowns()
			del self.skillDict[uiSlot]
			if uiSlot in self.serverSkillVnums:
				del self.serverSkillVnums[uiSlot]
			if uiSlot in self.skillCooldowns:
				del self.skillCooldowns[uiSlot]
			if not self.skillDict:
				self.skillsEnabled = False
				self.skillsStateButton.SetText("Off")
			self.RefreshSkills()

	def GetPotionDisplayValue(self, itemVnum, inventorySlot):
		#auto_hunt: courage cape repeats on a configurable five-second interval.
		if itemVnum == 70038:
			return "5"

		item.SelectItem(itemVnum)
		itemType = item.GetItemType()
		subType = item.GetItemSubType()

		if itemType == item.ITEM_TYPE_BLEND:
			return str(max(1,
				player.GetItemMetinSocket(inventorySlot, 2)))

		if itemType == item.ITEM_TYPE_USE and subType in (
			item.USE_POTION, item.USE_POTION_NODELAY):
			return "50"

		if subType == item.USE_ABILITY_UP:
			return str(max(1, item.GetValue(1)))
		if subType == item.USE_POTION_CONTINUE:
			return str(max(1, item.GetValue(2)))
		if subType == item.USE_AFFECT:
			return str(max(1, item.GetValue(3)))
		if subType == item.USE_SPECIAL:
			return "1"
		return "1"

	def RefreshPotions(self):
		if not self.potionSlots:
			return

		for uiSlot in xrange(MAX_POTIONS):
			self.potionSlots.ClearSlot(uiSlot)
			self.GetChild("potion_value_%d_text" % uiSlot).SetText("0")
			self.potionSlotState[uiSlot] = (0, 0)

		for uiSlot, inventorySlot in self.potionDict.items():
			itemVnum = player.GetItemIndex(inventorySlot)
			itemCount = player.GetItemCount(inventorySlot)
			if itemVnum > 0 and itemCount > 0:
				self.potionSlots.SetItemSlot(uiSlot, itemVnum, itemCount)
				self.potionSlotState[uiSlot] = (itemVnum, itemCount)
				if uiSlot not in self.potionValues:
					self.potionValues[uiSlot] = int(
						self.GetPotionDisplayValue(itemVnum, inventorySlot))
				value = max(1, min(self.GetPotionValueLimit(itemVnum),
					self.potionValues[uiSlot]))
				self.potionValues[uiSlot] = value
				self.GetChild("potion_value_%d_text" % uiSlot).SetText(
					str(value))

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
		if uiSlot not in self.potionValues:
			self.potionValues[uiSlot] = int(
				self.GetPotionDisplayValue(itemVnum, inventorySlot))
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
			self.potionValues.pop(uiSlot, None)
			if not self.potionDict:
				self.potionsEnabled = False
				self.potionsStateButton.SetText("Off")
			self.RefreshPotions()

	def SendConfiguration(self):
		self.CommitSkillCooldowns()
		self.CommitPotionValues()
		net.SendChatPacket("/auto_hunt clear")
		net.SendChatPacket("/auto_hunt levels %d %d %d %d" %
			(int(self.attackFilterEnabled), int(self.metinsOnly),
			 self.minLevelOffset, self.maxLevelOffset))
		net.SendChatPacket("/auto_hunt focus %d %d" %
			(int(self.focusEnabled), self.focusRangeMeters))
		net.SendChatPacket("/auto_hunt revive %d" %
			int(self.resurrectionEnabled))
		player.SetAutoHuntFocus(self.focusEnabled, self.focusRangeMeters)
		for uiSlot in sorted(self.serverSkillVnums.keys()):
			skillSlotNumber = self.skillDict.get(uiSlot, -1)
			skillVnum = self.serverSkillVnums[uiSlot]
			if skillSlotNumber >= 0:
				skillVnum = player.GetSkillIndex(skillSlotNumber) or skillVnum
			if skillVnum:
				cooldown = self.skillCooldowns.get(
					uiSlot, self.GetSkillCooldown(skillSlotNumber, skillVnum))
				net.SendChatPacket("/auto_hunt skill %d %d" %
					(skillVnum, cooldown))
		for uiSlot in sorted(self.potionDict.keys()):
			inventorySlot = self.potionDict[uiSlot]
			if player.GetItemIndex(inventorySlot) > 0:
				net.SendChatPacket("/auto_hunt item %d %d %d" %
					(inventorySlot, uiSlot,
					 self.potionValues.get(uiSlot, 50)))
		net.SendChatPacket("/auto_hunt skills_enabled %d" %
			int(self.skillsEnabled))
		net.SendChatPacket("/auto_hunt potions_enabled %d" %
			int(self.potionsEnabled))
		#auto_hunt: this command returns a full configuration snapshot, so send it
		#after the skill/item commands above have rebuilt the server-side state.
		net.SendChatPacket("/auto_hunt dragon_buffs %d" %
			self.dragonBuffMask)

	def Save(self):
		if self.isActive:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Pare o Auto Hunt antes de salvar a configuração.")
			return
		profileName = self.profileNameEdit.GetText().strip()
		if not profileName:
			chat.AppendChat(chat.CHAT_TYPE_INFO,
				"Digite um nome para a configuração.")
			return
		profileName = profileName[:16]
		if self.selectedProfile < 0:
			freeProfiles = [index for index in xrange(MAX_PROFILES)
				if not self.profileSavedMask & (1 << index)]
			if not freeProfiles:
				chat.AppendChat(chat.CHAT_TYPE_INFO,
					"O limite de configurações salvas foi atingido.")
				return
			self.selectedProfile = freeProfiles[0]
		profileNameHex = EncodeProfileName(profileName)
		self.SendConfiguration()
		net.SendChatPacket("/auto_hunt save")
		net.SendChatPacket("/auto_hunt profile save %d %s" %
			(self.selectedProfile + 1, profileNameHex))

	def Start(self):
		if self.isActive:
			return
		self.SendConfiguration()
		net.SendChatPacket("/auto_hunt start")

	def Stop(self):
		net.SendChatPacket("/auto_hunt stop")
		player.SetAutoHuntFocus(False, self.focusRangeMeters)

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
		net.SendChatPacket("/auto_hunt profiles")
		self.Show()
		self.SetTop()

	def Close(self):
		self.Hide()

	def OnPressEscapeKey(self):
		self.Close()
		return True
