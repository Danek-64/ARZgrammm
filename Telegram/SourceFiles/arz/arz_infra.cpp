// This is the source code of ARZGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "arz/arz_infra.h"

#include "arz/data/arz_database.h"
#include "arz/features/translator/arz_translator.h"
#include "arz/ui/arz_logo.h"
#include "arz/utils/rc_manager.h"
#include "arz/arz_lang.h"
#include "arz/arz_settings.h"
#include "arz/arz_ui_settings.h"
#include "arz/arz_worker.h"
#include "lang/lang_instance.h"
#include "ui/chat/chat_style_radius.h"

#ifdef Q_OS_WIN
#include "arz/utils/windows_utils.h"
#endif // Q_OS_WIN

namespace ArzInfra {
namespace {

void InitLang() {
	const auto id = Lang::GetInstance().id();
	const auto baseId = Lang::GetInstance().baseId();
	if (id.isEmpty()) {
		LOG(("Language is not loaded"));
		return;
	}
	ArzLanguage::init();
	ArzLanguage::currentInstance()->fetchLanguage(id, baseId);
}

void InitUiSettings() {
	const auto &settings = ArzSettings::getInstance();

	ArzUiSettings::setMonoFont(settings.monoFont());
	ArzUiSettings::setWideMultiplier(settings.wideMultiplier());
	ArzUiSettings::setMaterialSwitches(settings.materialSwitches());
	ArzUiSettings::setAvatarCorners(settings.avatarCorners());
	Ui::SetAppliedBubbleRadius(settings.messageBubbleRadius());
}

void InitDatabase() {
	ArzDatabase::initialize();
}

void InitWorker() {
	ArzWorker::initialize();
}

void InitRCManager() {
	RCManager::getInstance().start();
}

void InitTranslator() {
	Arz::Translator::TranslateManager::init();
}

void InitIcon() {
#ifdef Q_OS_WIN
	ArzAssets::loadAppIco();
	reloadAppIconFromTaskBar();
#endif
}

} // namespace

void init() {
	InitLang();
	InitDatabase();
	InitUiSettings();
	InitIcon();
	InitWorker();
	InitRCManager();
	InitTranslator();
}

} // namespace ArzInfra
