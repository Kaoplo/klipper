#pragma once
#include "recording_engine/config/recording_config.h"
#include <QWidget>
class QLineEdit;
class QSpinBox;
class QLabel;
namespace klipper {
class OutputSettings : public QWidget {
    Q_OBJECT
public:
    OutputSettings();
    void load(const RecordingConfig &config);
    void apply(RecordingConfig &config) const;
    void updateEstimate(const RecordingConfig &config);
    bool valid() const;
signals:
    void changed();

private:
    struct Fields {
        QLineEdit *directory;
        QLineEdit *pattern;
        QLabel *preview;
    };
    Fields recording_, replay_;
    QSpinBox *seconds_;
    QLabel *estimate_;
};
} // namespace klipper
