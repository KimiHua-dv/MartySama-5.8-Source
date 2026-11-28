import app, ui, chat, guild, net, uitooltip, localeInfo, item

FESTIVAL_LIST_ACTIVE = 0
FESTIVAL_LIST_UNAVAILABLE = 1

FEST_MISSION_AVAILABLE = 0
FEST_MISSION_IN_PROGRESS = 1
FEST_MISSION_COMPLETED = 2
FEST_MISSION_FAILED = 3

class FestivalMissionItem(ui.ListBoxEx.Item):
	def __init__(self, festival, mission):
		ui.ListBoxEx.Item.__init__(self)
		self.children = []
		
		self.missionID = int(mission["id"])
		
		self.card = ui.ThinBoardCircle()
		self.card.SetParent(self)
		self.card.SetPosition(0, 0)
		self.card.SetSize(332, 88)
		self.card.Show()

		iconBoard = ui.ThinBoardCircle()
		iconBoard.SetParent(self.card)
		iconBoard.SetSize(42, 42)
		iconBoard.SetPosition(5, 22)
		iconBoard.Show()
		self.children.append(iconBoard)

		image = ui.ExpandedImageBox()
		image.SetParent(iconBoard)
		image.SetPosition(1, 1)
		missionType = mission["type"]
		if missionType == 1:
			image.LoadImage("bl_teleport/mobs/8003.tga")
		elif missionType == 2:
			image.LoadImage("bl_teleport/mobs/2414.tga")
		elif missionType == 3:
			image.LoadImage("bl_teleport/mobs/pvp.tga")
		elif missionType == 4:
			image.LoadImage("icon/auto_1.tga")
		iw, ih = image.GetWidth(), image.GetHeight()
		if iw > 0 and ih > 0:
			image.SetScale(40.0 / iw, 40.0 / ih)
		image.Show()
		self.children.append(image)

		def AddText(y, value, width=195):
			line = ui.TextLine()
			line.SetParent(self.card)
			line.SetPosition(55, y)
			line.SetText(value)
			line.SetLimitWidth(width)
			line.Show()
			self.children.append(line)
			return line

		AddText(5, mission["title"])
		AddText(20, mission["description"])
		AddText(36, "%d pontos | Objetivo: %d | Limite: %d min" % (
			mission["points"], mission["target_count"], mission["time_limit"] // 60
		))

		self.progress = int(mission["progress"])
		self.targetCount = int(mission["target_count"])
		self.hasCountdown = (mission["status"] == 1)
		self.endTime = app.GetTime() + max(0, int(mission["remaining_time"]))

		self.progressTimerText = AddText(52, "")
		self.lastDisplayedSecond = None
		self.UpdateTimer(app.GetTime())

		playerName = mission["player_name"] or ""
		if mission["is_owner"]:
			responsible = "Voce"
		elif playerName:
			responsible = playerName
		else:
			responsible = "Nao atribuida"
		AddText(68, "Responsavel: %s" % responsible)

		statusLabels = {0: "Disponivel", 1: "Em curso", 2: "Concluida", 3: "Falhou"}
		status = ui.TextLine()
		status.SetParent(self.card)
		status.SetPosition(258, 7)
		status.SetHorizontalAlignCenter()
		status.SetLimitWidth(68)
		status.SetText(statusLabels.get(mission["status"], "Indisp."))
		status.Show()
		self.children.append(status)
		self.statusText = status

		if mission["status"] == 0:
			self.acceptButton = ui.Button()
			self.acceptButton.SetParent(self.card)
			self.acceptButton.SetUpVisual("d:/ymir work/ui/public/small_button_01.sub")
			self.acceptButton.SetOverVisual("d:/ymir work/ui/public/small_button_02.sub")
			self.acceptButton.SetDownVisual("d:/ymir work/ui/public/small_button_03.sub")
			self.acceptButton.SetEvent(ui.__mem_func__(festival.AcceptMission), mission["id"])
			self.acceptButton.SetPosition(263, 38)
			self.acceptButton.SetText("Aceitar")
			self.acceptButton.Show()
			self.children.append(self.acceptButton)

	def UpdateProgress(self, progress, status):
		self.progress = int(progress)

		statusLabels = {
			0: "Disponivel",
			1: "Em curso",
			2: "Concluida",
			3: "Falhou"
		}

		status = int(status)
		self.statusText.SetText(statusLabels.get(status, "Indisp."))

		if status != 1:
			self.hasCountdown = False

		self.lastDisplayedSecond = None
		self.UpdateTimer(app.GetTime())
		
	def UpdateTimer(self, currentTime):
		if self.hasCountdown:
			remaining = max(0, int(self.endTime - currentTime))
			if remaining == self.lastDisplayedSecond:
				return
			self.lastDisplayedSecond = remaining
			remainingText = "%02d:%02d" % (remaining // 60, remaining % 60)
		else:
			if self.lastDisplayedSecond == -1:
				return
			self.lastDisplayedSecond = -1
			remainingText = "--:--"

		self.progressTimerText.SetText("Progresso: %d/%d | Restante: %s" % (
			self.progress, self.targetCount, remainingText
		))

class FestivalChestRewardItem(ui.ListBoxEx.Item):

	def __init__(self, reward, chance=0.0):
		ui.ListBoxEx.Item.__init__(self)

		self.children = []

		self.card = ui.ThinBoardCircle()
		self.card.SetParent(self)
		self.card.SetPosition(0, 0)
		self.card.SetSize(320, 54)
		self.card.Show()

		def AddText(y, value, width=255):
			textLine = ui.TextLine()
			textLine.SetParent(self.card)
			textLine.SetPosition(55, y)
			textLine.SetText(value)
			textLine.SetLimitWidth(width)
			textLine.Show()

			self.children.append(textLine)
			return textLine

		if not reward or reward["vnum"] <= 0:
			AddText(18, "Nenhuma recompensa cadastrada")
			return

		vnum = int(reward["vnum"])

		image = ui.ExpandedImageBox()
		image.SetParent(self.card)
		image.SetPosition(7, 7)

		try:
			item.SelectItem(vnum)

			iconPath = item.GetIconImageFileName()
			itemName = item.GetItemName()

			if iconPath:
				image.LoadImage(iconPath)

			imageWidth = image.GetWidth()
			imageHeight = image.GetHeight()

			if imageWidth > 0 and imageHeight > 0:
				image.SetScale(
					40.0 / imageWidth,
					40.0 / imageHeight
				)

			image.Show()

		except:
			itemName = "Item %d" % vnum

		self.children.append(image)

		AddText(5, itemName)

		AddText(
			25,
			"Quantidade: %d-%d | Chance: %.2f%%" % (
				reward["min_count"],
				reward["max_count"],
				chance
			)
		)
		
class FestivalRuleItem(ui.ListBoxEx.Item):

	def __init__(self, title, description):
		ui.ListBoxEx.Item.__init__(self)

		self.children = []

		self.card = ui.ThinBoardCircle()
		self.card.SetParent(self)
		self.card.SetPosition(0, 0)
		self.card.SetSize(340, 56)
		self.card.Show()

		titleText = ui.TextLine()
		titleText.SetParent(self.card)
		titleText.SetPosition(10, 5)
		titleText.SetText(title)
		titleText.SetFontName(localeInfo.UI_DEF_FONT)
		titleText.SetOutline()
		titleText.SetPackedFontColor(0xFFFFD27A)
		titleText.Show()

		descriptionText = ui.TextLine()
		descriptionText.SetParent(self.card)
		descriptionText.SetPosition(10, 27)
		descriptionText.SetText(description)
		descriptionText.SetLimitWidth(320)
		descriptionText.SetFontName(localeInfo.UI_DEF_FONT)
		descriptionText.SetOutline()
		descriptionText.Show()

		self.children.append(titleText)
		self.children.append(descriptionText)
		
class FestivalParticipationItem(ui.ListBoxEx.Item):

	def __init__(self, missionID, title, points, status):
		ui.ListBoxEx.Item.__init__(self)

		self.children = []

		self.card = ui.ThinBoardCircle()
		self.card.SetParent(self)
		self.card.SetPosition(0, 0)
		self.card.SetSize(340, 56)
		self.card.Show()

		titleText = ui.TextLine()
		titleText.SetParent(self.card)
		titleText.SetPosition(10, 8)
		titleText.SetText(title)
		titleText.SetLimitWidth(315)
		titleText.SetOutline()
		titleText.Show()

		statusText = ui.TextLine()
		statusText.SetParent(self.card)
		statusText.SetPosition(10, 31)
		statusText.SetOutline()

		if int(status) == FEST_MISSION_COMPLETED:
			statusText.SetText(
				"Concluida | Pontos ganhos: %d" % int(points)
			)
			statusText.SetPackedFontColor(0xFF80E080)

		else:
			statusText.SetText(
				"Falhou | Pontos ganhos: 0"
			)
			statusText.SetPackedFontColor(0xFFFF7070)

		statusText.Show()

		self.children.append(titleText)
		self.children.append(statusText)
		
class Festival(ui.ScriptWindow):
	def __init__(self):
		ui.ScriptWindow.__init__(self)

		self.missions = []
		self.missionItems = []
		
		self.activeTab = "missions"

		self.selectedRewardChest = 1

		self.chestRewardData = {
			1: {"points": 200, "items": []},
			2: {"points": 500, "items": []},
			3: {"points": 1000, "items": []},
			4: {"points": 1500, "items": []},
			5: {"points": 2000, "items": []}
		}

		self.TotalPoints = 0
		self.RewardProgress = 0
		self.PendingPoints = 0
		self.ClaimedChests = 0
		self.AcceptedMissions = 0

		self.maxFestivalPoints = 2000
		self.listStatus = FESTIVAL_LIST_ACTIVE

		self.PendingChestCounts = [0, 0, 0, 0, 0]
		
		self.PersonalContribution = 0
		self.ContributionRank = 0
		self.RenewalCount = 0
		self.NextRenewalSeconds = 0
		self.NextRenewalEndTime = 0
		self.lastRenewalSecond = None
		self.EventRemainingSeconds = 0
		self.EventEndTime = 0
		self.EventStartedAt = ""
		self.EventEndsAt = ""
		self.lastEventSecond = None
		self.rankingRows = []
		self.LoadWindow()

	def LoadWindow(self):
		pyScrLoader = ui.PythonScriptLoader()
		pyScrLoader.LoadScriptFile(self, "uiscript/festival.py")

		self.board = self.GetChild("board")
		self.eventDescription1 = self.GetChild("event_description_1")
		self.eventDescription2 = self.GetChild("event_description_2")
		self.eventDescription3 = self.GetChild("event_description_3")
		self.eventRemaining = self.GetChild("event_remaining")
		self.eventPeriodStart = self.GetChild("event_period_start")
		self.eventPeriodEnd = self.GetChild("event_period_end")

		self.eventRemaining.SetLimitWidth(138)
		self.eventPeriodStart.SetLimitWidth(138)
		self.eventPeriodEnd.SetLimitWidth(138)
		self.painel_missoes = self.GetChild("painel_central")
		# Reutilizar a barra declarada no uiscript/festival.py.
		self.missionScrollBar = self.GetChild("mission_scrollbar")
		self.missionListBox = ui.ListBoxEx()
		self.missionListBox.SetParent(self.painel_missoes)
		self.missionListBox.SetPosition(8, 28)
		self.missionListBox.SetViewItemCount(3)
		self.missionListBox.SetItemStep(92)
		self.missionListBox.SetItemSize(332, 88)
		self.missionListBox.SetScrollBar(self.missionScrollBar)
		self.missionListBox.Show()
		self.missionScrollBar.Hide()
		self.board.SetCloseEvent(ui.__mem_func__(self.Close))
		self.mission = self.GetChild("btn_m")
		self.mission.SetEvent(ui.__mem_func__(self.ShowMissionsTab))
		self.guildName = self.GetChild("Nome")
		self.guildLevel = self.GetChild("Nivel")
		self.guildPoint = self.GetChild("Pontos")
		self.painel_progresso = self.GetChild("painel_lateral_d_1")
		self.painel_MM = self.GetChild("painel_lateral_d_3")
		self.painel_informacoes = self.GetChild("painel_lateral_d_4")
		self.infoContribution = self.GetChild("info_contribution")
		self.infoRank = self.GetChild("info_rank")
		self.infoRenewals = self.GetChild("info_renewals")
		self.infoNextRenewal = self.GetChild("info_next_renewal")
		self.painel_reconpensa = self.GetChild("painel_central_baixo")
		self.btn_resgate = self.GetChild("btn_resgate")
		self.btn_resgate.SetEvent(ui.__mem_func__(self.RewardChest))
		self.btn_renovar = self.GetChild("renovar")
		self.btn_renovar.SetEvent(ui.__mem_func__(self.RenewMissions))
		self.btn_rules = self.GetChild("btn_re")
		self.btn_rules.SetEvent(ui.__mem_func__(self.ShowRulesTab))

		self.btnRewards = self.GetChild("btn_r")
		self.btnRewards.SetEvent(ui.__mem_func__(self.ShowRewardTab))

		self.centralHeaderText = self.GetChild(
			"central_header_text"
)

		self.rankingPanel = self.GetChild("ranking_panel")
		self.rankingPanel.Hide()

		self.rankingStatus = ui.TextLine()
		self.rankingStatus.SetParent(self.rankingPanel)
		self.rankingStatus.SetPosition(186, 220)
		self.rankingStatus.SetHorizontalAlignCenter()
		self.rankingStatus.SetText("")
		self.rankingStatus.SetOutline()
		self.rankingStatus.Hide()

		self.btn_classificacao = self.GetChild("btn_c")
		self.btn_classificacao.SetEvent(ui.__mem_func__(self.ShowRankingTab))
		
		self.btn_participacao = self.GetChild("btn_p")
		self.btn_participacao.SetEvent(ui.__mem_func__(self.ShowParticipationTab))

		self.statusMessages = []

		messages = [
			"Festival de Guildas encerrado",
			"ou não está em execução.",
			"Aguarde a próxima edição do evento."
		]

		for index, message in enumerate(messages):
			panelWidth = 372
			textLine = ui.TextLine()
			textLine.SetParent(self.painel_missoes)
			textLine.SetPosition(12, 145 + index * 20)
			textLine.SetPosition(panelWidth / 2, 145 + index * 20)
			textLine.SetHorizontalAlignCenter()
			textLine.SetText(message)
			textLine.Hide()

			self.statusMessages.append(textLine)
		
				# -------------------------------------------------
		# Estilizacao do cabecalho do Festival
		# -------------------------------------------------

		# Descricao
		eventDescription = [
			self.eventDescription1,
			self.eventDescription2,
			self.eventDescription3
		]

		for textLine in eventDescription:
			textLine.SetFontName(localeInfo.UI_DEF_FONT)
			textLine.SetPackedFontColor(0xFFF2E6D0)
			textLine.SetOutline()
			textLine.SetFeather(False)

		# Contagem regressiva
		self.eventRemaining.SetFontName("Verdana:20")
		self.eventRemaining.SetPackedFontColor(0xFFFFD27A)
		self.eventRemaining.SetOutline()
		self.eventRemaining.SetFeather(True)

		# Periodo do evento
		for textLine in (
			self.eventPeriodStart,
			self.eventPeriodEnd
		):
			textLine.SetFontName(localeInfo.UI_DEF_FONT)
			textLine.SetPackedFontColor(0xFFD8D0C0)
			textLine.SetOutline()
			textLine.SetFeather(False)
			
		self.RefreshGuildInfos()
		self.CreateGuildGauge()
		self.CreateMissionGauge()
		self.CreateRewardGauge()
		
		self.CreateChestRewardUI()
		self.ClearFestivalChestRewards()
		self.CreateRulesUI()
		self.CreateParticipationUI()
		
		self.ShowMissionsTab()

	def ShowParticipationTab(self):

		self.activeTab = "participations"

		self.rankingPanel.Hide()

		self.painel_missoes.Show()
		self.painel_reconpensa.Show()

		# Esconder missoes.
		self.missionListBox.Hide()
		self.missionScrollBar.Hide()

		for message in self.statusMessages:
			message.Hide()

		# Esconder recompensas.
		for button in self.rewardTabButtons:
			button.Hide()

		for chestIndex in range(1, 6):
			self.rewardLists[chestIndex].Hide()
			self.rewardScrollBars[chestIndex].Hide()

		# Esconder regras, se a interface ja estiver criada.
		if hasattr(self, "rulesListBox"):
			self.rulesListBox.Hide()
			self.rulesScrollBar.Hide()

		self.centralHeaderText.SetText("Minhas Participacoes")

		self.participationListBox.Show()
		self.participationStatus.Show()

		# Solicitar dados atualizados ao servidor.
		self.ClearFestivalParticipations()

		net.SendFestivalParticipations()
		
	def ShowRulesTab(self):

		self.activeTab = "rules"

		# Garantir que o painel central esteja visível.
		self.rankingPanel.Hide()
		self.painel_missoes.Show()
		self.painel_reconpensa.Show()

		# Esconder missões.
		self.missionListBox.Hide()
		self.missionScrollBar.Hide()
		self.participationListBox.Hide()
		self.participationScrollBar.Hide()
		self.participationStatus.Hide()

		for message in self.statusMessages:
			message.Hide()

		# Esconder controles dos baús.
		for button in self.rewardTabButtons:
			button.Hide()

		for chestIndex in range(1, 6):
			self.rewardLists[chestIndex].Hide()
			self.rewardScrollBars[chestIndex].Hide()

		# Mostrar regras.
		self.centralHeaderText.SetText("Regras do Festival")

		self.rulesListBox.Show()

		if len(self.rulesListBox.itemList) > 4:
			self.rulesScrollBar.Show()
		else:
			self.rulesScrollBar.Hide()

		self.rulesScrollBar.SetPos(0)
		
	def RenewMissions(self):
		net.SendFestivalRenewMissions()
	
	def SetFestivalListStatus(self, status):
		self.listStatus = int(status)

		# Limpar missoes antigas ao receber qualquer novo estado.
		self.missions = []

		self.RefreshMissionList()
	
	def RewardChest(self):
		net.SendFestivalClaimPending()
		
	def Open(self):
		self.Show()

	def Close(self):
		if hasattr(self, "chestToolTip"):
			self.chestToolTip.HideToolTip()
		self.Hide()

	def OnPressEscapeKey(self):
		self.Close()
		return True

	def OnPressExitKey(self):
		self.Close()
		return True

	def ClearFestivalMissions(self):
		self.missions = []

		self.RefreshMissionList()

	def ReloadMissionVisuals(self):
		self.RefreshMissionList()
	
	def RefreshGuildInfos(self):
		guild_name = guild.GetGuildName()
		guild_level = guild.GetGuildLevel()
		guild_points = self.TotalPoints
		if not guild_name:
			guild_name = "Sem guilda"
			self.guildName.SetText("Guilda: %s" % guild_name)
			return
		self.guildName.SetText("Guilda: %s" % guild_name)
		self.guildLevel.SetText("Nivel: %s" % guild_level)
		self.guildPoint.SetText("Pontos: %s" % guild_points)
	
	def AppendFestivalMission(self, mission_id, title, description, points,mission_type, target_vnum, target_count,time_limit, status, progress, remaining_time,player_name, is_owner):
		mission = {
			"id": int(mission_id),
			"title": title,
			"description": description,
			"points": int(points),
			"type": int(mission_type),
			"target_vnum": int(target_vnum),
			"target_count": int(target_count),
			"time_limit": int(time_limit),
			"status": int(status),
			"progress": int(progress),
			"remaining_time": int(remaining_time),
			"player_name": player_name,
			"is_owner": int(is_owner)
		}

		self.missions.append(mission)
		self.RefreshMissionList()

	
	
	def AcceptMission(self, mission_id):
		mission_id = int(mission_id)
		if mission_id <= 0:
			return

		net.SendFestivalMissionAccept(mission_id)



	def RefreshMissionList(self):

		for message in self.statusMessages:
			message.Hide()

		self.missionListBox.RemoveAllItems()
		self.missionItems = []

		if self.listStatus == FESTIVAL_LIST_UNAVAILABLE:

			self.missionScrollBar.Hide()

			if self.activeTab == "missions":

				self.missionListBox.Show()

				for message in self.statusMessages:
					message.Show()

			else:
				self.missionListBox.Hide()

			return

		if not self.missions:

			self.missionScrollBar.Hide()

			if self.activeTab == "missions":
				self.missionListBox.Show()
			else:
				self.missionListBox.Hide()

			return

		for mission in self.missions:

			itemEntry = FestivalMissionItem(
				self,
				mission
			)

			self.missionListBox.AppendItem(
				itemEntry
			)

			self.missionItems.append(itemEntry)

		if self.activeTab == "missions":

			self.missionListBox.Show()

			if len(self.missions) > 3:

				self.missionScrollBar.SetMiddleBarSize(
					min(
						1.0,
						3.0 / float(len(self.missions))
					)
				)

				self.missionScrollBar.Show()

			else:
				self.missionScrollBar.Hide()

			self.missionScrollBar.SetPos(0)

		else:

			self.missionListBox.Hide()
			self.missionScrollBar.Hide()

	def OnUpdate(self):
		currentTime = app.GetTime()
		for missionItem in self.missionItems:
			missionItem.UpdateTimer(currentTime)
		self.UpdateRenewalTimer(currentTime)
		self.UpdateEventHeader(currentTime)

	def CreateGuildGauge(self):
		self.guildGauge = ui.Gauge()
		self.guildGauge.SetParent(self.painel_progresso)
		self.guildGauge.MakeGauge(100, "blue")
		self.guildGauge.SetPosition(10, 40)
		self.guildGauge.Show()
		
		self.text_gaude = ui.TextLine()
		self.text_gaude.SetParent(self.painel_progresso)
		self.text_gaude.SetPosition(20, 50)
		self.text_gaude.SetText("Pontos : %d/%d" % (self.TotalPoints,self.maxFestivalPoints))
		self.text_gaude.Show()
		
		self.slot = ui.ExpandedImageBox()
		self.slot.SetParent(self.painel_progresso)
		self.slot.SetPosition(110, 25)
		self.slot.LoadImage("festival/slot.tga")
		self.slot.Show()
		self.RefreshGuildProgress()
		
	def RefreshGuildProgress(self):
		totalPoints = int(self.TotalPoints)

		# Progresso do ciclo atual.
		progress = totalPoints % self.maxFestivalPoints

		# Em um multiplo exato, mantem a barra cheia.
		if totalPoints > 0 and progress == 0:
			progress = self.maxFestivalPoints
		self.guildGauge.SetPercentage(progress,self.maxFestivalPoints)
		self.text_gaude.SetText("Pontos : %d/%d" % (progress,self.maxFestivalPoints))
		
	def CreateMissionGauge(self):
		self.MissionGauge = ui.Gauge()
		self.MissionGauge.SetParent(self.painel_MM)
		self.MissionGauge.MakeGauge(130, "purple")
		self.MissionGauge.SetPosition(10, 40)
		self.MissionGauge.SetPercentage(self.AcceptedMissions,2)
		self.MissionGauge.Show()

		self.textMission = ui.TextLine()
		self.textMission.SetParent(self.painel_MM)
		self.textMission.SetPosition(40, 50)
		self.textMission.SetText("Missões : %d/2" % self.AcceptedMissions)
		self.textMission.Show()
		
	def UpdateMemberMissionGauge(self):
		self.MissionGauge.SetPercentage(self.AcceptedMissions,2)
		self.textMission.SetText("Missões : %d/2" % self.AcceptedMissions)
		
	def CreateRewardGauge(self):
		self.RewardGauge = ui.Gauge()
		self.RewardGauge.SetParent(self.painel_reconpensa)
		self.RewardGauge.MakeGauge(350, "red")
		self.RewardGauge.SetPosition(10, 40)
		self.RewardGauge.Show()

		# TESTE TEMPORÁRIO: metade da barra
		self.UpdateRewardGauge()
		self.SetMilestone()

	def UpdateGuildState(self,total_points,reward_progress,pending_points,claimed_chests,
			pending_200,pending_500,pending_1000,pending_1500,pending_2000,
			accepted_missions,personal_contribution,contribution_rank,renewal_count,
			next_renewal_seconds,event_remaining_seconds,event_started_at,event_ends_at):

		self.TotalPoints = int(total_points)
		self.RewardProgress = int(reward_progress)
		self.PendingPoints = int(pending_points)
		self.ClaimedChests = int(claimed_chests)

		self.PendingChestCounts = [
			int(pending_200),
			int(pending_500),
			int(pending_1000),
			int(pending_1500),
			int(pending_2000)
		]

		self.AcceptedMissions = int(accepted_missions)

		self.PersonalContribution = int(personal_contribution)
		self.ContributionRank = int(contribution_rank)
		self.RenewalCount = int(renewal_count)

		self.NextRenewalSeconds = max(0, int(next_renewal_seconds))
		self.NextRenewalEndTime = app.GetTime() + self.NextRenewalSeconds
		self.lastRenewalSecond = None
		
		self.EventRemainingSeconds = max(0, int(event_remaining_seconds))
		self.EventEndTime = (app.GetTime() + self.EventRemainingSeconds)
		self.EventStartedAt = str(event_started_at)
		self.EventEndsAt = str(event_ends_at)
		self.lastEventSecond = None

		self.UpdateEventHeader(app.GetTime())
		self.UpdateRenewalTimer(app.GetTime())
		self.RefreshGuildInfos()
		self.RefreshGuildProgress()
		self.UpdateRewardGauge()
		self.UpdateMileStone()
		self.UpdateMemberMissionGauge()

		self.RefreshFestivalInformation()
		
	def AddTestPoints(self, amount):
		self.RewardProgress += amount
		self.RewardProgress = min(self.RewardProgress, self.maxFestivalPoints)
		self.UpdateRewardGauge()
		self.UpdateMileStone()
		self.RefreshGuildProgress()
		self.RefreshGuildInfos()
	
	def UpdateRewardGauge(self):
		totalPoints = int(self.TotalPoints)

		# Progresso do ciclo atual.
		progress = totalPoints % self.maxFestivalPoints

		# Em um multiplo exato, mantem a barra cheia.
		if totalPoints > 0 and progress == 0:
			progress = self.maxFestivalPoints

		self.RewardGauge.SetPercentage(progress,self.maxFestivalPoints)
		
	def UpdateMileStone(self):
		milestones = [
			(200, self.rec_1),
			(500, self.rec_2),
			(1000, self.rec_3),
			(1500, self.rec_4),
			(2000, self.rec_5)
		]

		for index, (points, image) in enumerate(milestones):

			pending = self.PendingChestCounts[index]

			if pending > 0:
				# Existem recompensas aguardando resgate.
				image.LoadImage(
					"festival/rec_%d_1.tga" % (index + 1)
				)

				self.chestStatus[index].SetText(str(pending))

			else:
				# Sem recompensas pendentes: volta ao estado bloqueado.
				image.LoadImage(
					"festival/rec_%d.tga" % (index + 1)
				)

				self.chestStatus[index].SetText("")
			
	def SetMilestone(self):
		self.chestToolTip = uitooltip.ToolTip()
		self.chestToolTip.HideToolTip()

		self.rec_1 = ui.ExpandedImageBox()
		self.rec_1.SetParent(self.painel_reconpensa)
		self.rec_1.SetPosition(50, 30)
		self.rec_1.LoadImage("festival/rec_1.tga")
		self.rec_1.Show()
		
		self.text = ui.TextLine()
		self.text.SetParent(self.painel_reconpensa)
		self.text.SetPosition(58, 60)
		self.text.SetText("200")
		self.text.Show()
		
		self.rec_2 = ui.ExpandedImageBox()
		self.rec_2.SetParent(self.painel_reconpensa)
		self.rec_2.SetPosition(103, 30)
		self.rec_2.LoadImage("festival/rec_2.tga")
		self.rec_2.Show()
		
		self.textrec_2 = ui.TextLine()
		self.textrec_2.SetParent(self.painel_reconpensa)
		self.textrec_2.SetPosition(111, 60)
		self.textrec_2.SetText("500")
		self.textrec_2.Show()
		
		self.rec_3 = ui.ExpandedImageBox()
		self.rec_3.SetParent(self.painel_reconpensa)
		self.rec_3.SetPosition(185, 30)
		self.rec_3.LoadImage("festival/rec_3.tga")
		self.rec_3.Show()
		
		self.textrec_3 = ui.TextLine()
		self.textrec_3.SetParent(self.painel_reconpensa)
		self.textrec_3.SetPosition(192, 60)
		self.textrec_3.SetText("1000")
		self.textrec_3.Show()
		
		self.rec_4 = ui.ExpandedImageBox()
		self.rec_4.SetParent(self.painel_reconpensa)
		self.rec_4.SetPosition(265, 30)
		self.rec_4.LoadImage("festival/rec_4.tga")
		self.rec_4.Show()
		
		self.textrec_4 = ui.TextLine()
		self.textrec_4.SetParent(self.painel_reconpensa)
		self.textrec_4.SetPosition(272, 60)
		self.textrec_4.SetText("1500")
		self.textrec_4.Show()
		
		self.rec_5 = ui.ExpandedImageBox()
		self.rec_5.SetParent(self.painel_reconpensa)
		self.rec_5.SetPosition(335, 30)
		self.rec_5.LoadImage("festival/rec_5.tga")
		self.rec_5.Show()
		
		self.textrec_5 = ui.TextLine()
		self.textrec_5.SetParent(self.painel_reconpensa)
		self.textrec_5.SetPosition(343, 60)
		self.textrec_5.SetText("2000")
		self.textrec_5.Show()
		
		self.chestStatus = []

		chestPositions = [50, 103, 185, 265, 335]

		for x in chestPositions:
			status = ui.TextLine()
			status.SetParent(self.painel_reconpensa)

			status.SetPosition(x + 25, 48)
			status.SetHorizontalAlignCenter()
			status.SetText("")
			status.SetFontColor(1.0, 0.25, 0.25)
			status.SetOutline()
			status.Show()

			self.chestStatus.append(status)
			
		chestImages = [
			self.rec_1,
			self.rec_2,
			self.rec_3,
			self.rec_4,
			self.rec_5
		]

		chestPoints = [200, 500, 1000, 1500, 2000]

		for index, image in enumerate(chestImages):
			image.SAFE_SetStringEvent("MOUSE_OVER_IN",self.ShowChestToolTip,chestPoints[index])
			image.SAFE_SetStringEvent("MOUSE_OVER_OUT",self.HideChestToolTip)

		self.UpdateMileStone()

		self.UpdateMileStone()
		
	def ShowChestToolTip(self, points):
		self.chestToolTip.ClearToolTip()
		self.chestToolTip.toolTipWidth = 250
		self.chestToolTip.SetTitle("Bau de recompensa - %d pontos" % points)
		self.chestToolTip.AppendTextLine("Os numeros indicam a quantidade",0xffffffff)
		self.chestToolTip.AppendTextLine("de baus disponiveis para resgate.",0xffffffff)
		self.chestToolTip.AppendTextLine("Confira as recompensas na aba",0xffffffff)
		self.chestToolTip.AppendTextLine("Recompensas.",0xffffffff)
		self.chestToolTip.ShowToolTip()

	def HideChestToolTip(self):
		self.chestToolTip.HideToolTip()
		
	def UpdateMissionProgress(self, mission_id, progress, status):
		mission_id = int(mission_id)
		progress = int(progress)
		status = int(status)

		for mission in self.missions:
			if mission["id"] == mission_id:
				mission["progress"] = progress
				mission["status"] = status
				break
		else:
			return

		for missionItem in self.missionItems:
			if missionItem.missionID == mission_id:
				missionItem.UpdateProgress(progress, status)
				return
				
	def RefreshFestivalInformation(self):
		self.infoContribution.SetText("Contribuição: %d pts" % self.PersonalContribution)
		if self.ContributionRank > 0:
			self.infoRank.SetText(
				"Posicao: %d" % self.ContributionRank
			)
		else:
			self.infoRank.SetText("Posição: -")
		self.infoRenewals.SetText("Renovações: %d" % self.RenewalCount)
		self.UpdateRenewalTimer(app.GetTime())

	def UpdateRenewalTimer(self, currentTime):
		remaining = max(0,int(self.NextRenewalEndTime - currentTime))
		if remaining == self.lastRenewalSecond:
			return
		self.lastRenewalSecond = remaining
		hours = remaining // 3600
		minutes = (remaining % 3600) // 60
		seconds = remaining % 60

		self.infoNextRenewal.SetText("Proxima Renovação: %02d:%02d:%02d" % (hours,minutes,seconds))
		
	def UpdateEventHeader(self, currentTime):
		remaining = max(
			0,
			int(self.EventEndTime - currentTime)
		)

		if remaining != self.lastEventSecond:
			self.lastEventSecond = remaining

			days = remaining // 86400
			hours = (remaining % 86400) // 3600
			minutes = (remaining % 3600) // 60
			seconds = remaining % 60

			self.eventRemaining.SetText(
				"%dd %02d:%02d:%02d" % (
					days,
					hours,
					minutes,
					seconds
				)
			)

		if self.EventStartedAt:
			self.eventPeriodStart.SetText(
				"De %s" % self.EventStartedAt
			)
		else:
			self.eventPeriodStart.SetText("Evento indisponível")

		if self.EventEndsAt:
			self.eventPeriodEnd.SetText(
				"Até %s" % self.EventEndsAt
			)
		else:
			self.eventPeriodEnd.SetText("")
			
	def ShowMissionsTab(self):
		self.activeTab = "missions"

		# Ocultar classificação e garantir que o painel central esteja visível.
		self.rankingPanel.Hide()
		self.rulesListBox.Hide()
		self.rulesScrollBar.Hide()
		self.participationListBox.Hide()
		self.participationScrollBar.Hide()
		self.participationStatus.Hide()
		self.painel_missoes.Show()
		self.painel_reconpensa.Show()

		# Restaurar o título.
		self.centralHeaderText.SetText("Missões")

		# Esconder os controles exclusivos de recompensas.
		for button in self.rewardTabButtons:
			button.Hide()

		for chestIndex in range(1, 6):
			self.rewardLists[chestIndex].Hide()
			self.rewardScrollBars[chestIndex].Hide()

		# Recriar a visualização das missões conforme o estado atual.
		self.RefreshMissionList()


	def ShowRewardTab(self):
		self.activeTab = "rewards"

		# Garantir que o painel correto esteja visível.
		self.rankingPanel.Hide()
		self.rulesListBox.Hide()
		self.rulesScrollBar.Hide()
		self.participationListBox.Hide()
		self.participationScrollBar.Hide()
		self.participationStatus.Hide()
		self.painel_missoes.Show()
		self.painel_reconpensa.Show()

		# Esconder a lista de missões.
		self.missionListBox.Hide()
		self.missionScrollBar.Hide()

		for message in self.statusMessages:
			message.Hide()

		# Mostrar os botões de seleção dos baús.
		for button in self.rewardTabButtons:
			button.Show()

		self.SelectRewardChest(self.selectedRewardChest)

	def ShowRankingTab(self):
		self.activeTab = "ranking"
		self.painel_missoes.Hide()
		self.painel_reconpensa.Hide()
		self.rulesListBox.Hide()
		self.rulesScrollBar.Hide()
		self.participationListBox.Hide()
		self.participationScrollBar.Hide()
		self.participationStatus.Hide()
		self.rankingPanel.Show()

		self.ClearFestivalGuildRanking()

		net.SendFestivalGuildRanking()

	def ClearFestivalGuildRanking(self):
		for row in self.rankingRows:
			for textLine in row:
				textLine.Hide()

		self.rankingRows = []

		self.rankingStatus.SetText("Carregando classificacao...")
		self.rankingStatus.Show()

	def AppendFestivalGuildRankingEntry(self, rank, name, points, is_self):
		rank = int(rank)
		points = int(points)
		is_self = int(is_self)

		rowY = 60 + len(self.rankingRows) * 30

		rankText = ui.TextLine()
		rankText.SetParent(self.rankingPanel)
		rankText.SetPosition(14, rowY)

		if rank > 0:
			rankText.SetText("%d" % rank)
		else:
			rankText.SetText("-")

		nameText = ui.TextLine()
		nameText.SetParent(self.rankingPanel)
		nameText.SetPosition(65, rowY)

		if is_self:
			nameText.SetText("%s (Voce)" % name)
		else:
			nameText.SetText(name)

		nameText.SetLimitWidth(205)

		pointsText = ui.TextLine()
		pointsText.SetParent(self.rankingPanel)
		pointsText.SetPosition(280, rowY)
		pointsText.SetText("%d pts" % points)

		for textLine in (rankText, nameText, pointsText):
			textLine.SetFontName(localeInfo.UI_DEF_FONT)
			textLine.SetOutline()

			if is_self:
				textLine.SetPackedFontColor(0xFFFFD27A)
			else:
				textLine.SetPackedFontColor(0xFFE6E0D0)

			textLine.Show()

		self.rankingRows.append(
			(rankText, nameText, pointsText)
		)

	def FinishFestivalGuildRanking(self, count):
		if int(count) == 0:
			self.rankingStatus.SetText(
				"Nenhum membro encontrado na classificacao."
			)
			self.rankingStatus.Show()
		else:
			self.rankingStatus.Hide()
			
	def CreateChestRewardUI(self):

		self.rewardTabButtons = []
		self.rewardLists = {}
		self.rewardScrollBars = {}

		chestLabels = [
			"200",
			"500",
			"1K",
			"1.5K",
			"2K"
		]

		# Botões representados pelos ícones dos baús.
		for index in range(1, 6):

			button = ui.Button()
			button.SetParent(self.painel_missoes)

			button.SetPosition(
				8 + ((index - 1) * 66),
				20
			)

			chestIconOver = "festival/rec_%d.tga" % index
			chestIconIn = "festival/rec_%d_1.tga" % index

			button.SetUpVisual(chestIconIn)
			button.SetOverVisual(chestIconOver)
			button.SetDownVisual(chestIconIn)

			button.SetSize(44, 44)

			button.SetEvent(
				ui.__mem_func__(self.SelectRewardChest),
				index
			)

			button.Show()

			self.rewardTabButtons.append(button)

			# Barra de rolagem individual.
			scrollBar = ui.ScrollBar()
			scrollBar.SetParent(self.painel_missoes)

			scrollBar.SetPosition(345, 62)
			scrollBar.SetScrollBarSize(245)

			scrollBar.Hide()

			# Lista individual do bau.
			listBox = ui.ListBoxEx()
			listBox.SetParent(self.painel_missoes)

			listBox.SetPosition(8, 62)

			listBox.SetViewItemCount(4)
			listBox.SetItemStep(58)
			listBox.SetItemSize(320, 54)

			listBox.SetScrollBar(scrollBar)

			listBox.Show()
			listBox.Hide()

			self.rewardLists[index] = listBox
			self.rewardScrollBars[index] = scrollBar

			button.Hide()


	def ClearFestivalChestRewards(self):

		self.chestRewardData = {
			1: {"points": 200, "items": []},
			2: {"points": 500, "items": []},
			3: {"points": 1000, "items": []},
			4: {"points": 1500, "items": []},
			5: {"points": 2000, "items": []}
		}


	def AppendFestivalChestReward(self,chestIndex,requiredPoints,vnum,weight,minCount,maxCount):
		chestIndex = int(chestIndex)

		if chestIndex not in self.chestRewardData:
			return

		self.chestRewardData[chestIndex]["points"] = int(
			requiredPoints
		)

		if int(vnum) <= 0:
			return

		reward = {
			"vnum": int(vnum),
			"weight": int(weight),
			"min_count": int(minCount),
			"max_count": int(maxCount)
		}

		self.chestRewardData[chestIndex]["items"].append(
			reward
		)


	def RefreshFestivalChestRewards(self):

		for chestIndex in range(1, 6):

			listBox = self.rewardLists[chestIndex]
			scrollBar = self.rewardScrollBars[chestIndex]

			listBox.RemoveAllItems()

			rewards = self.chestRewardData[
				chestIndex
			]["items"]

			# Somar os pesos de todas as recompensas do baú.
			totalWeight = sum(
				reward["weight"] for reward in rewards
			)

			if not rewards or totalWeight <= 0:

				listBox.AppendItem(
					FestivalChestRewardItem(None)
				)

			else:

				for reward in rewards:

					chance = (
						float(reward["weight"]) /
						float(totalWeight)
					) * 100.0

					listBox.AppendItem(
						FestivalChestRewardItem(
							reward,
							chance
						)
					)

			if len(listBox.itemList) > 4:

				scrollBar.SetMiddleBarSize(
					min(
						1.0,
						4.0 / float(len(listBox.itemList))
					)
				)

			scrollBar.SetPos(0)
			scrollBar.Hide()

		if self.activeTab == "rewards":
			self.SelectRewardChest(
				self.selectedRewardChest
			)

	def SelectRewardChest(self, chestIndex):

		chestIndex = int(chestIndex)

		if chestIndex not in self.rewardLists:
			return

		self.selectedRewardChest = chestIndex

		for index in range(1, 6):

			self.rewardLists[index].Hide()
			self.rewardScrollBars[index].Hide()

		listBox = self.rewardLists[chestIndex]
		scrollBar = self.rewardScrollBars[chestIndex]

		listBox.Show()

		if len(listBox.itemList) > 4:
			scrollBar.Show()

		points = self.chestRewardData[
			chestIndex
		]["points"]

		self.centralHeaderText.SetText(
			"Recompensas - Bau de %d pontos" % points
		)

	def CreateRulesUI(self):

		self.rulesScrollBar = ui.ScrollBar()
		self.rulesScrollBar.SetParent(self.painel_missoes)
		self.rulesScrollBar.SetPosition(350, 34)
		self.rulesScrollBar.SetScrollBarSize(270)
		self.rulesScrollBar.SetMiddleBarSize(1.0)
		self.rulesScrollBar.Hide()

		self.rulesListBox = ui.ListBoxEx()
		self.rulesListBox.SetParent(self.painel_missoes)
		self.rulesListBox.SetPosition(8, 34)
		self.rulesListBox.SetViewItemCount(4)
		self.rulesListBox.SetItemStep(62)
		self.rulesListBox.SetItemSize(340, 56)
		self.rulesListBox.SetScrollBar(self.rulesScrollBar)

		rules = [
			(
				"Duração do Festival",
				"Cada edição possui duração prevista de 7 dias."
			),
			(
				"Missões da Guilda",
				"São disponibilizadas 5 missões a cada ciclo."
			),
			(
				"Limite Individual",
				"Cada jogador pode aceitar até 2 missões por ciclo."
			),
			(
				"Missões Simultâneas",
				"Você só pode ter 1 missão em andamento por vez."
			),
			(
				"Prazo das Missões",
				"Cada missão possui seu próprio limite de tempo."
			),
			(
				"Falha por Expiração",
				"Missões expiradas são marcadas automaticamente como falha."
			),
			(
				"Pontuação da Guilda",
				"Os pontos conquistados são acumulados pela guilda."
			),
			(
				"Renovação Manual",
				"Somente o líder pode renovar pagando 300.000 Gold."
			),
			(
				"Limite de Renovações",
				"A guilda pode realizar 2 renovações manuais por ciclo."
			),
			(
				"Renovação Automática",
				"Novas missões são distribuídas ao iniciar outro ciclo."
			),
			(
				"Baús do Festival",
				"Os marcos são 200, 500, 1.000, 1.500 e 2.000 pontos."
			),
			(
				"Resgate Individual",
				"Cada jogador possui seus próprios resgates de baús."
			),
			(
				"Sorteio das Recompensas",
				"As chances dependem dos pesos cadastrados em cada baú."
			)
		]

		for title, description in rules:
			self.rulesListBox.AppendItem(
				FestivalRuleItem(title, description)
			)

		totalRules = len(self.rulesListBox.itemList)

		self.rulesScrollBar.SetMiddleBarSize(
			min(1.0, 4.0 / float(totalRules))
		)

		self.rulesListBox.Show()
		self.rulesListBox.Hide()
		
	def OnPressEscapeKey(self):
		self.Hide()
		return True
		
	def OnPressExitKey(self):
		self.Close()
		return True
		
	
	def OnMouseWheel(self, nLen):

		if not self.IsShow():
			return False

		scrollBar = None

		# Aba Missões
		if self.activeTab == "missions":

			if self.missionListBox.IsShow():
				scrollBar = self.missionScrollBar

		# Aba Recompensas
		elif self.activeTab == "rewards":

			chestIndex = self.selectedRewardChest

			if chestIndex in self.rewardLists:
				if self.rewardLists[chestIndex].IsShow():
					scrollBar = self.rewardScrollBars[chestIndex]

		# Aba Regras
		elif self.activeTab == "rules":

			if self.rulesListBox.IsShow():
				scrollBar = self.rulesScrollBar
				
		elif self.activeTab == "participations":

			if self.participationListBox.IsShow():
				scrollBar = self.participationScrollBar
				
		# Sem lista ou barra visível: não consumir o evento.
		if not scrollBar or not scrollBar.IsShow():
			return False

		if nLen > 0:
			scrollBar.OnUp()
		else:
			scrollBar.OnDown()

		return True
		
	def CreateParticipationUI(self):

		self.participationScrollBar = ui.ScrollBar()
		self.participationScrollBar.SetParent(self.painel_missoes)
		self.participationScrollBar.SetPosition(350, 34)
		self.participationScrollBar.SetScrollBarSize(270)
		self.participationScrollBar.Hide()

		self.participationListBox = ui.ListBoxEx()
		self.participationListBox.SetParent(self.painel_missoes)
		self.participationListBox.SetPosition(8, 34)
		self.participationListBox.SetViewItemCount(4)
		self.participationListBox.SetItemStep(62)
		self.participationListBox.SetItemSize(340, 56)
		self.participationListBox.SetScrollBar(
			self.participationScrollBar
		)
		self.participationListBox.Hide()

		self.participationStatus = ui.TextLine()
		self.participationStatus.SetParent(self.painel_missoes)
		self.participationStatus.SetPosition(186, 180)
		self.participationStatus.SetHorizontalAlignCenter()
		self.participationStatus.SetOutline()
		self.participationStatus.SetText("")
		self.participationStatus.Hide()
	
	def ClearFestivalParticipations(self):
		self.participationListBox.RemoveAllItems()
		self.participationStatus.SetText("Carregando participacoes...")
		self.participationStatus.Show()
		self.participationScrollBar.Hide()


	def AppendFestivalParticipation(self,missionID,title,points,status):
		item = FestivalParticipationItem(missionID,title,points,status)
		self.participationListBox.AppendItem(item)


	def FinishFestivalParticipations(self, count):
		count = int(count)
		if count == 0:
			self.participationStatus.SetText("Nenhuma participacao concluida ou falhada.")
			self.participationStatus.Show()
		else:
			self.participationStatus.Hide()
		total = len(self.participationListBox.itemList)
		if total > 4:
			self.participationScrollBar.SetMiddleBarSize(min(1.0, 4.0 / float(total)))
			self.participationScrollBar.Show()
		else:
			self.participationScrollBar.Hide()
		self.participationScrollBar.SetPos(0)
		