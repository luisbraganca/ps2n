// SPDX-FileCopyrightText: 2002-2026 PCSX2 Dev Team
// SPDX-License-Identifier: GPL-3.0+
//
// The window that holds PCSX2's settings pages in the wizard (docs/adr/0032):
// PCSX2's SettingsWindow class (pcsx2-qt/Settings/SettingsWindow.h, used
// unchanged), implemented here from PCSX2's own pcsx2-qt/Settings/
// SettingsWindow.cpp, with the pages a game has and none of the rest. PCSX2's
// pages are compiled unchanged; each is given this window and reads and writes
// the game's settings through it, a file of its own over the defaults (the
// base layer the wizard sets up), as PCSX2's per-game settings do.
//
// Left out, as ADR 0032 has it: the settings of PCSX2's program (its
// interface, game list, BIOS, folders), what the core draws over the picture
// (ADR 0012), RetroAchievements and debugging; and PCSX2's per-game dialogs
// opened from its game list, which the wizard has not got. What PS2Native
// carries out in PCSX2's place is shown but fixed (setupUi).

#include "game_settings.h"

#include "QtHost.h"
#include "QtUtils.h"
#include "Settings/AdvancedSettingsWidget.h"
#include "Settings/AudioSettingsWidget.h"
#include "Settings/DEV9SettingsWidget.h"
#include "Settings/EmulationSettingsWidget.h"
#include "Settings/GameCheatSettingsWidget.h"
#include "Settings/GameFixSettingsWidget.h"
#include "Settings/GamePatchSettingsWidget.h"
#include "Settings/GameSummaryWidget.h"
#include "Settings/GraphicsSettingsWidget.h"
#include "Settings/MemoryCardSettingsWidget.h"
#include "Settings/SettingsWindow.h"

#include "pcsx2/GameList.h"
#include "pcsx2/Host.h"
#include "pcsx2/INISettingsInterface.h"

#include "common/Assertions.h"
#include "common/FileSystem.h"

#include <QtGui/QWheelEvent>
#include <QtGui/QStandardItemModel>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDateTimeEdit>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QScrollBar>

namespace
{
	// The game the wizard is making, which PCSX2 would look up in its game
	// list: the wizard has none, and keeps the one entry.
	const GameList::Entry* s_game = nullptr;
} // namespace

SettingsWindow::SettingsWindow()
	: QWidget(nullptr)
	, m_disc_crc(0)
{
	setupUi(nullptr);
}

SettingsWindow::SettingsWindow(std::unique_ptr<INISettingsInterface> sif, const GameList::Entry* game,
	std::string serial, u32 disc_crc, QString filename)
	: QWidget(nullptr)
	, m_sif(std::move(sif))
	, m_filename(std::move(filename))
	, m_game_list_filename(game ? game->path : std::string())
	, m_serial(std::move(serial))
	, m_disc_crc(disc_crc)
{
	if (game)
		s_game = game;
	setupUi(game);
}

SettingsWindow::~SettingsWindow() = default;

SettingsInterface* SettingsWindow::getSettingsInterface() const
{
	return m_sif.get();
}

void SettingsWindow::setupUi(const GameList::Entry* game)
{
	m_ui.setupUi(this);
	setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

	// What is fixed (below) is kept out of the game's settings file too, so that
	// a value written there before does not stand: the same list the runtime
	// refuses a game's file by (game_settings.h). Before the pages read the
	// file.
	if (m_sif)
	{
		// (Found first and taken out after: whether one of the FPU's clamping
		// mode's keys may stay is what the three of them say together.)
		bool changed = false;
		std::vector<std::pair<const char*, std::string>> fixed_keys;
		for (const char* section : ps2n::game::kFixedSections)
		{
			for (const auto& [key, value] : m_sif->GetKeyValueList(section))
			{
				if (!ps2n::game::MaySet(*m_sif, section, key))
					fixed_keys.emplace_back(section, key);
			}
		}
		for (const auto& [section, key] : fixed_keys)
		{
			m_sif->DeleteValue(section, key.c_str());
			changed = true;
		}
		for (const auto& [section, key] : ps2n::game::kFixedKeys)
		{
			if (m_sif->ContainsValue(section, key))
			{
				m_sif->DeleteValue(section, key);
				changed = true;
			}
		}
		if (changed)
			QtHost::SaveGameSettings(m_sif.get(), true);
	}

	if (isPerGameSettings())
	{
		QString summary = tr("<strong>Summary</strong><hr>This page shows details about the selected game. Changing the Input "
							 "Profile will set the controller binding scheme for this game to whichever profile is chosen, instead "
							 "of the default (Shared) configuration. The track list and dump verification can be used to determine "
							 "if your disc image matches a known good dump. If it does not match, the game may be broken.");
		if (game)
		{
			addWidget(new GameSummaryWidget(game, this, m_ui.settingsContainer), tr("Summary"),
				QStringLiteral("file-list-line"), std::move(summary));
		}
		else
		{
			QLabel* placeholder_label = new QLabel(tr("Summary is unavailable for files not present in game list."), m_ui.settingsContainer);
			placeholder_label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
			addWidget(placeholder_label, tr("Summary"), QStringLiteral("file-list-line"), std::move(summary));
		}

		m_ui.restoreDefaultsButton->setVisible(false);
		m_ui.footerLayout->removeWidget(m_ui.restoreDefaultsButton);
		m_ui.restoreDefaultsButton->deleteLater();
		m_ui.restoreDefaultsButton = nullptr;
	}
	else
	{
		m_ui.copyGlobalSettingsButton->setVisible(false);
		m_ui.footerLayout->removeWidget(m_ui.copyGlobalSettingsButton);
		m_ui.copyGlobalSettingsButton->deleteLater();
		m_ui.copyGlobalSettingsButton = nullptr;

		m_ui.clearGameSettingsButton->setVisible(false);
		m_ui.footerLayout->removeWidget(m_ui.clearGameSettingsButton);
		m_ui.clearGameSettingsButton->deleteLater();
		m_ui.clearGameSettingsButton = nullptr;
	}

	addWidget(m_emulation_settings = new EmulationSettingsWidget(this, m_ui.settingsContainer), tr("Emulation"),
		QStringLiteral("emulation-line"),
		tr("<strong>Emulation Settings</strong><hr>These options determine the configuration of frame pacing and game "
		   "settings.<br><br>Mouse over an option for additional information, and Shift+Wheel to scroll this panel."));

	if (isPerGameSettings())
	{
		addWidget(m_game_patch_settings_widget = new GamePatchSettingsWidget(this, m_ui.settingsContainer),
			tr("Patches"), QStringLiteral("band-aid-line"),
			tr("<strong>Patches</strong><hr>This section allows you to select optional patches to apply to the game, "
			   "which may provide performance, visual, or gameplay improvements."));
		addWidget(m_game_cheat_settings_widget = new GameCheatSettingsWidget(this, m_ui.settingsContainer),
			tr("Cheats"), QStringLiteral("cheats-line"),
			tr("<strong>Cheats</strong><hr>This section allows you to select which cheats you wish to enable. You "
			   "cannot enable/disable cheats without labels for old-format pnach files, those will automatically "
			   "activate if the main cheat enable option is checked."));
		addWidget(m_game_fix_settings_widget = new GameFixSettingsWidget(this, m_ui.settingsContainer), tr("Game Fixes"),
			QStringLiteral("tools-line"),
			tr("<strong>Game Fixes Settings</strong><hr>Game Fixes can work around incorrect emulation in some titles.<br>However, they can "
			   "also cause problems in games if used incorrectly.<br>It is best to leave them all disabled unless advised otherwise.") +
				tr("<br><br><b>PS2Native applies the fixes PCSX2's database gives the game, and all but one can be changed here. "
				   "That one stays as the database has it: the Goemon TLB fix, which lives in PCSX2's translation of the code.</b>"));
	}

	addWidget(m_graphics_settings = new GraphicsSettingsWidget(this, m_ui.settingsContainer), tr("Graphics"), QStringLiteral("image-fill"),
		tr("<strong>Graphics Settings</strong><hr>These options determine the configuration of the graphical output.<br><br>Mouse over an "
		   "option for additional information, and Shift+Wheel to scroll this panel."));
	addWidget(m_audio_settings = new AudioSettingsWidget(this, m_ui.settingsContainer), tr("Audio"), QStringLiteral("volume-up-line"),
		tr("<strong>Audio Settings</strong><hr>These options control the audio output of the console.<br><br>Mouse over an option for "
		   "additional information, and Shift+Wheel to scroll this panel."));
	addWidget(m_memory_card_settings = new MemoryCardSettingsWidget(this, m_ui.settingsContainer), tr("Memory Cards"),
		QStringLiteral("memcard-line"),
		tr("<strong>Memory Card Settings</strong><hr>Create and configure Memory Cards here.<br><br>Mouse over an option for "
		   "additional information, and Shift+Wheel to scroll this panel."));
	addWidget(m_dev9_settings = new DEV9SettingsWidget(this, m_ui.settingsContainer), tr("Network & HDD"), QStringLiteral("global-line"),
		tr("<strong>Network & HDD Settings</strong><hr>These options control the network connectivity and internal HDD storage of the "
		   "console.<br><br>Mouse over an option for additional information, and Shift+Wheel to scroll this panel."));
	addWidget(m_advanced_settings = new AdvancedSettingsWidget(this, m_ui.settingsContainer), tr("Advanced"),
		QStringLiteral("warning-line"),
		tr("<strong>Advanced Settings</strong><hr>These are advanced options to determine the configuration of the simulated "
		   "console.<br><br>Mouse over an option for additional information, and Shift+Wheel to scroll this panel.") +
			tr("<br><br><b>What PS2Native carries out in PCSX2's place, the processors and the time they count, stays as PCSX2 "
			   "has it, which the game's code was checked against, but for the rounding modes, the VUs' clamping modes, the EE "
			   "FPU's Normal and Full, wait loop detection, INTC spin detection, fast memory access, Instant VU1 and the mVU flag "
			   "hack, checked with each setting.</b>"));

	// What PS2Native carries out in PCSX2's place (the EE, its FPU, the VUs,
	// the IOP, and the time they count), and what the runtime decides itself,
	// is fixed (docs/adr/0032, decision 2): shown as PCSX2 has it, which the
	// game's code has been checked against, and not changeable yet. Not among
	// them: the EE's cycle rate, checked at every rate (G17), and what was
	// checked at every value since (docs/adr/0069): five speed hacks, INTC
	// spin detection, wait loop detection, EE cycle skipping, Instant VU1 and
	// the mVU flag hack; fast memory access; the game fixes PCSX2's core
	// carries out itself; the rounding modes and the VUs' clamping modes; of
	// the EE FPU's clamping modes, Normal and Full; the game fixes of the VUs,
	// the FPU and the EE's translation but the Goemon TLB fix
	// (ps2n::game::kChangeableKeys, kFpuClampKeys). Each fixed one says so, in
	// its help and its tooltip.
	{
		const QString why = tr("Fixed by PS2Native: its translation of the game's code follows PCSX2's with this setting as it is "
							   "here, and has not been checked with others yet.");
		const auto fix = [this, &why](QWidget* widget) {
			widget->setEnabled(false);
			widget->setToolTip(why);
			if (auto it = m_widget_help_text_map.find(widget); it != m_widget_help_text_map.end())
				it.value() += QStringLiteral("<br><br><b>") + why + QStringLiteral("</b>");
		};
		const auto fix_named = [&fix](QWidget* page, std::initializer_list<const char*> names) {
			if (!page)
				return;
			for (const char* name : names)
			{
				if (QWidget* widget = page->findChild<QWidget*>(QString::fromLatin1(name)))
					fix(widget);
			}
		};
		fix_named(m_advanced_settings,
			{"eeRecompiler", "eeCache", "pauseOnTLBMiss", "extraMemory", "vu0Recompiler", "vu1Recompiler", "iopRecompiler",
				"gameFixes", "patches", "backupSaveStates", "savestateCompressionLevel", "saveStateOnShutdown",
				"savestateCompressionMethod", "pineEnable"});
		// Of the EE FPU's clamping modes, None and Extra + Preserve Sign are fixed
		// (game_settings.h): they are in the box, and cannot be chosen. The box
		// has PCSX2's modes in the order of their numbers, behind the settings of
		// all games where it edits one game's.
		if (QComboBox* box = m_advanced_settings ? m_advanced_settings->findChild<QComboBox*>(QStringLiteral("eeClampMode")) : nullptr)
		{
			const int first = isPerGameSettings() ? 1 : 0;
			const QString why_mode = tr("Fixed by PS2Native: what PCSX2 computes in this mode depends on how it keeps the FPU's registers, "
										"which its translation of the game's code does not follow.");
			if (auto* modes = qobject_cast<QStandardItemModel*>(box->model()))
			{
				for (int item = first; item < modes->rowCount(); item++)
				{
					if (ps2n::game::FollowsFpuClampMode(static_cast<u32>(item - first)))
						continue;
					modes->item(item)->setEnabled(false);
					modes->item(item)->setToolTip(why_mode);
				}
			}
			if (auto it = m_widget_help_text_map.find(box); it != m_widget_help_text_map.end())
				it.value() += QStringLiteral("<br><br><b>") +
							  tr("PS2Native follows Normal and Full. None and Extra + Preserve Sign cannot be chosen: what PCSX2 computes in "
								 "them depends on how it keeps the FPU's registers. A game PCSX2's database gives a mode is played in that.") +
							  QStringLiteral("</b>");
		}
		// (Not among them either: PCSX2's VU thread, "MTVU", docs/adr/0051; the
		// rounding modes, the VUs' clamping modes, wait loop detection, INTC spin
		// detection, fast memory access, Instant VU1 and the mVU flag hack, which
		// the game's own compile decides its code with, docs/adr/0069.)
		fix_named(m_emulation_settings, {"manuallySetRealTimeClock", "rtcUseSystemLocaleFormat"});
		// (Nor EE cycle skipping, docs/adr/0069.)
		if (m_emulation_settings)
		{
			for (QDateTimeEdit* clock : m_emulation_settings->findChildren<QDateTimeEdit*>())
				fix(clock);
		}
		// The game fixes of the processors PS2Native carries out: it applies those
		// PCSX2's database gives the game. Each box is named after its setting.
		if (m_game_fix_settings_widget)
		{
			for (QCheckBox* box : m_game_fix_settings_widget->findChildren<QCheckBox*>())
			{
				if (!ps2n::game::IsChangeableKey("EmuCore/Gamefixes", box->objectName().toStdString()))
					fix(box);
			}
		}
	}

	m_ui.settingsCategory->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
	m_ui.settingsCategory->setCurrentRow(0);
	m_ui.settingsContainer->setCurrentIndex(0);
	m_ui.helpText->setText(m_category_help_text[0]);
	connect(m_ui.settingsCategory, &QListWidget::currentRowChanged, this, &SettingsWindow::onCategoryCurrentRowChanged);
	connect(m_ui.closeButton, &QPushButton::clicked, this, &SettingsWindow::close);
	if (m_ui.restoreDefaultsButton)
		connect(m_ui.restoreDefaultsButton, &QPushButton::clicked, this, &SettingsWindow::onRestoreDefaultsClicked);
	if (m_ui.copyGlobalSettingsButton)
		connect(m_ui.copyGlobalSettingsButton, &QPushButton::clicked, this, &SettingsWindow::onCopyGlobalSettingsClicked);
	if (m_ui.clearGameSettingsButton)
		connect(m_ui.clearGameSettingsButton, &QPushButton::clicked, this, &SettingsWindow::onClearSettingsClicked);
}

void SettingsWindow::closeEvent(QCloseEvent*)
{
}

QString SettingsWindow::getCategory() const
{
	return m_ui.settingsCategory->item(m_ui.settingsCategory->currentRow())->text();
}

void SettingsWindow::setCategory(const char* category)
{
	// the titles in the category list will be translated.
	const QString translated_category(tr(category));

	for (int i = 0; i < m_ui.settingsCategory->count(); i++)
	{
		if (translated_category == m_ui.settingsCategory->item(i)->text())
		{
			// will also update the visible widget
			m_ui.settingsCategory->setCurrentRow(i);
			break;
		}
	}
}

void SettingsWindow::onCategoryCurrentRowChanged(int row)
{
	m_ui.settingsContainer->setCurrentIndex(row);
	m_ui.helpText->setText(m_category_help_text[row]);
}

// Only the settings of all games have defaults to go back to, and the wizard
// edits one game's: the button is not there (setupUi).
void SettingsWindow::onRestoreDefaultsClicked()
{
}

void SettingsWindow::onCopyGlobalSettingsClicked()
{
	if (!isPerGameSettings())
		return;

	if (QMessageBox::question(this, tr("PCSX2 Settings"),
			tr("The configuration for this game will be replaced by the current global settings.\n\nAny current setting values will be "
			   "overwritten.\n\nDo you want to continue?"),
			QMessageBox::Yes, QMessageBox::No) != QMessageBox::Yes)
	{
		return;
	}

	{
		auto lock = Host::GetSettingsLock();
		Pcsx2Config::CopyConfiguration(m_sif.get(), *Host::Internal::GetBaseSettingsLayer());
		Pcsx2Config::ClearInvalidPerGameConfiguration(m_sif.get());
	}
	saveAndReloadGameSettings();

	reopen(tr("Per-game configuration copied from global settings."));
}

void SettingsWindow::onClearSettingsClicked()
{
	if (!isPerGameSettings())
		return;

	if (QMessageBox::question(this, tr("PCSX2 Settings"),
			tr("The configuration for this game will be cleared.\n\nAny current setting values will be lost.\n\nDo you want to continue?"),
			QMessageBox::Yes, QMessageBox::No) != QMessageBox::Yes)
	{
		return;
	}

	m_game_cheat_settings_widget->disableAllCheats();
	m_game_patch_settings_widget->disableAllPatches();

	Pcsx2Config::ClearConfiguration(m_sif.get());
	saveAndReloadGameSettings();

	reopen(tr("Per-game configuration cleared."));
}

// The pages again, read from the game's file as it now is: PCSX2 opens a new
// window in this one's place, and so does the wizard, with the game it has.
void SettingsWindow::reopen(const QString& message)
{
	if (!m_sif)
		return;

	std::unique_ptr<INISettingsInterface> new_sif = std::make_unique<INISettingsInterface>(m_sif->GetFileName());
	if (FileSystem::FileExists(new_sif->GetFileName().c_str()))
		new_sif->Load();

	SettingsWindow* dlg = new SettingsWindow(std::move(new_sif), s_game, m_serial, m_disc_crc, m_filename);
	dlg->QWidget::setWindowTitle(windowTitle());

	QtHost::RunOnUIThread([this, dlg, message]() {
		close();
		deleteLater();
		dlg->show();
		if (!message.isEmpty())
			QMessageBox::information(dlg, tr("PCSX2 Settings"), message);
	});
}

void SettingsWindow::addWidget(QWidget* widget, QString title, QString icon, QString help_text)
{
	const int index = m_ui.settingsCategory->count();

	QListWidgetItem* item = new QListWidgetItem(m_ui.settingsCategory);
	item->setText(title);
	if (!icon.isEmpty())
		item->setIcon(QIcon::fromTheme(icon));

	m_ui.settingsContainer->addWidget(widget);

	m_category_help_text[index] = std::move(help_text);
}

void SettingsWindow::registerWidgetHelp(QObject* object, QString title, QString recommended_value, QString text)
{
	if (!object)
		return;

	// construct rich text with formatted description
	QString full_text;
	full_text += "<table width='100%' cellpadding='0' cellspacing='0'><tr><td><strong>";
	full_text += title;
	full_text += "</strong></td><td align='right'><strong>";
	full_text += tr("Recommended Value");
	full_text += ": </strong>";
	full_text += recommended_value;
	full_text += "</td></table><hr>";
	full_text += text;

	m_widget_help_text_map[object] = std::move(full_text);
	object->installEventFilter(this);
}

bool SettingsWindow::eventFilter(QObject* object, QEvent* event)
{
	if (event->type() == QEvent::Enter)
	{
		auto iter = m_widget_help_text_map.constFind(object);
		if (iter != m_widget_help_text_map.end())
		{
			m_current_help_widget = object;
			m_ui.helpText->setText(iter.value());
		}
	}
	else if (event->type() == QEvent::Leave)
	{
		if (m_current_help_widget)
		{
			m_current_help_widget = nullptr;
			m_ui.helpText->setText(m_category_help_text[m_ui.settingsCategory->currentRow()]);
		}
	}
	else if (event->type() == QEvent::Wheel)
	{
		if (handleWheelEvent(static_cast<QWheelEvent*>(event)))
			return true;
	}

	return QWidget::eventFilter(object, event);
}

bool SettingsWindow::handleWheelEvent(QWheelEvent* event)
{
	if (!(event->modifiers() & Qt::ShiftModifier))
		return false;

	const int amount = event->hasPixelDelta() ? event->pixelDelta().y() : (event->angleDelta().y() / 20);

	QScrollBar* sb = m_ui.helpText->verticalScrollBar();
	if (!sb)
		return false;

	sb->setSliderPosition(std::max(sb->sliderPosition() - amount, 0));
	return true;
}

void SettingsWindow::wheelEvent(QWheelEvent* event)
{
	if (handleWheelEvent(event))
		return;

	QWidget::wheelEvent(event);
}

void SettingsWindow::setWindowTitle(const QString& title)
{
	if (m_filename.isEmpty())
		QWidget::setWindowTitle(title);
	else
		QWidget::setWindowTitle(QStringLiteral("%1 [%2]").arg(title, m_filename));
}

void SettingsWindow::setSerial(std::string serial)
{
	m_serial = std::move(serial);
	emit discSerialChanged();
}

bool SettingsWindow::getEffectiveBoolValue(const char* section, const char* key, bool default_value) const
{
	bool value;
	if (m_sif && m_sif->GetBoolValue(section, key, &value))
		return value;
	else
		return Host::GetBaseBoolSettingValue(section, key, default_value);
}

int SettingsWindow::getEffectiveIntValue(const char* section, const char* key, int default_value) const
{
	int value;
	if (m_sif && m_sif->GetIntValue(section, key, &value))
		return value;
	else
		return Host::GetBaseIntSettingValue(section, key, default_value);
}

float SettingsWindow::getEffectiveFloatValue(const char* section, const char* key, float default_value) const
{
	float value;
	if (m_sif && m_sif->GetFloatValue(section, key, &value))
		return value;
	else
		return Host::GetBaseFloatSettingValue(section, key, default_value);
}

std::string SettingsWindow::getEffectiveStringValue(const char* section, const char* key, const char* default_value) const
{
	std::string value;
	if (!m_sif || !m_sif->GetStringValue(section, key, &value))
		value = Host::GetBaseStringSettingValue(section, key, default_value);
	return value;
}

std::optional<bool> SettingsWindow::getBoolValue(const char* section, const char* key, std::optional<bool> default_value) const
{
	std::optional<bool> value;
	if (m_sif)
	{
		bool bvalue;
		if (m_sif->GetBoolValue(section, key, &bvalue))
			value = bvalue;
		else
			value = default_value;
	}
	else
	{
		value = Host::GetBaseBoolSettingValue(section, key, default_value.value_or(false));
	}

	return value;
}

std::optional<int> SettingsWindow::getIntValue(const char* section, const char* key, std::optional<int> default_value) const
{
	std::optional<int> value;
	if (m_sif)
	{
		int ivalue;
		if (m_sif->GetIntValue(section, key, &ivalue))
			value = ivalue;
		else
			value = default_value;
	}
	else
	{
		value = Host::GetBaseIntSettingValue(section, key, default_value.value_or(0));
	}

	return value;
}

std::optional<float> SettingsWindow::getFloatValue(const char* section, const char* key, std::optional<float> default_value) const
{
	std::optional<float> value;
	if (m_sif)
	{
		float fvalue;
		if (m_sif->GetFloatValue(section, key, &fvalue))
			value = fvalue;
		else
			value = default_value;
	}
	else
	{
		value = Host::GetBaseFloatSettingValue(section, key, default_value.value_or(0.0f));
	}

	return value;
}

std::optional<std::string> SettingsWindow::getStringValue(
	const char* section, const char* key, std::optional<const char*> default_value) const
{
	std::optional<std::string> value;
	if (m_sif)
	{
		std::string svalue;
		if (m_sif->GetStringValue(section, key, &svalue))
			value = std::move(svalue);
		else if (default_value.has_value())
			value = default_value.value();
	}
	else
	{
		value = Host::GetBaseStringSettingValue(section, key, default_value.value_or(""));
	}

	return value;
}

void SettingsWindow::setBoolSettingValue(const char* section, const char* key, std::optional<bool> value)
{
	if (m_sif)
	{
		value.has_value() ? m_sif->SetBoolValue(section, key, value.value()) : m_sif->DeleteValue(section, key);
		saveAndReloadGameSettings();
	}
	else
	{
		value.has_value() ? Host::SetBaseBoolSettingValue(section, key, value.value()) : Host::RemoveBaseSettingValue(section, key);
		Host::CommitBaseSettingChanges();
	}
}

void SettingsWindow::setIntSettingValue(const char* section, const char* key, std::optional<int> value)
{
	if (m_sif)
	{
		value.has_value() ? m_sif->SetIntValue(section, key, value.value()) : m_sif->DeleteValue(section, key);
		saveAndReloadGameSettings();
	}
	else
	{
		value.has_value() ? Host::SetBaseIntSettingValue(section, key, value.value()) : Host::RemoveBaseSettingValue(section, key);
		Host::CommitBaseSettingChanges();
	}
}

void SettingsWindow::setFloatSettingValue(const char* section, const char* key, std::optional<float> value)
{
	if (m_sif)
	{
		value.has_value() ? m_sif->SetFloatValue(section, key, value.value()) : m_sif->DeleteValue(section, key);
		saveAndReloadGameSettings();
	}
	else
	{
		value.has_value() ? Host::SetBaseFloatSettingValue(section, key, value.value()) : Host::RemoveBaseSettingValue(section, key);
		Host::CommitBaseSettingChanges();
	}
}

void SettingsWindow::setStringSettingValue(const char* section, const char* key, std::optional<const char*> value)
{
	if (m_sif)
	{
		value.has_value() ? m_sif->SetStringValue(section, key, value.value()) : m_sif->DeleteValue(section, key);
		saveAndReloadGameSettings();
	}
	else
	{
		value.has_value() ? Host::SetBaseStringSettingValue(section, key, value.value()) : Host::RemoveBaseSettingValue(section, key);
		Host::CommitBaseSettingChanges();
	}
}

bool SettingsWindow::containsSettingValue(const char* section, const char* key) const
{
	if (m_sif)
		return m_sif->ContainsValue(section, key);
	else
		return Host::ContainsBaseSettingValue(section, key);
}

void SettingsWindow::removeSettingValue(const char* section, const char* key)
{
	if (m_sif)
	{
		m_sif->DeleteValue(section, key);
		saveAndReloadGameSettings();
	}
	else
	{
		Host::RemoveBaseSettingValue(section, key);
		Host::CommitBaseSettingChanges();
	}
}

void SettingsWindow::saveAndReloadGameSettings()
{
	pxAssert(m_sif);
	QtHost::SaveGameSettings(m_sif.get(), true);
}
