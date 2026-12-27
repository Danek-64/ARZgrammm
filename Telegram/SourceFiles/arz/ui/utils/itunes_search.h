// This is the source code of ARZGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#pragma once

#include <QtGui/QPixmap>

namespace Arz::Ui::Itunes {

[[nodiscard]] QPixmap FetchCover(
	const QString &performer,
	const QString &title,
	int sizeHintPx = 300,
	int timeoutMs = 5000);

} // namespace Arz::Ui::Itunes
