#pragma once

#include <memory>

#include <QtCore/QList>
#include <QtCore/QPointer>
#include <QtWidgets/QWidget>

#include "ZzWindowBackend.h"

namespace QWK {

class WidgetChrome;

} // namespace QWK

namespace ZzWindowKit {

class ZzSoftwareBackdrop;

/**
 * @brief 使用 QWindowKit WidgetChrome 的私有生产后端。
 */
class ZzQWindowKitBackend final : public ZzWindowBackend
{
public:
    ZzQWindowKitBackend();
    ~ZzQWindowKitBackend() override;

    [[nodiscard]] ZzCore::ZzResult<void> attach(QWidget *window) override;
    [[nodiscard]] ZzCore::ZzResult<void> configureChrome(
        const ZzWindowChromeConfiguration &configuration) override;
    [[nodiscard]] ZzWindowCapabilities capabilities() const noexcept override;
    [[nodiscard]] ZzCore::ZzResult<ZzWindowApplyState> setBackdrop(
        ZzWindowBackdrop backdrop) override;
    [[nodiscard]] ZzCore::ZzResult<ZzWindowApplyState> setColorScheme(
        ZzWindowColorScheme colorScheme) override;
    [[nodiscard]] ZzCore::ZzResult<void> setAlwaysOnTop(
        bool alwaysOnTop) override;
    [[nodiscard]] ZzCore::ZzResult<void> showSystemMenu(
        const QPoint &globalPosition) override;

private:
    [[nodiscard]] bool hasNativeHandle() const noexcept;
    [[nodiscard]] ZzCore::ZzResult<ZzWindowApplyState>
    setSoftwareBackdrop(bool enabled);

    QPointer<QWK::WidgetChrome> chrome_;
    QList<QPointer<QWidget>> configuredWidgets_;
    std::unique_ptr<ZzSoftwareBackdrop> softwareBackdrop_;
    QPointer<QWidget> host_;
    ZzWindowCapabilities capabilities_;
    ZzWindowBackdrop backdrop_ = ZzWindowBackdrop::None;
};

} // namespace ZzWindowKit
