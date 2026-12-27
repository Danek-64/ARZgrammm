#pragma once

#include "ui/toast/toast.h"

namespace Arz::Ui {

void ShowToastWithAction(
	::Ui::Toast::Config &&config,
	const QString &buttonText,
	Fn<void()> callback);

} // namespace Arz::Ui
