#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <memory>

// ---------------------------------------------------------------------------
//  Тёмно-фэнтезийный интерфейс для Crypt Synth / Crypt Drums.
//  Ручки-камни, рамки со срезанными углами, золото и кровь.
//  Под каждой ручкой есть число: кликни по нему, впиши значение, Enter.
//  Двойной клик по ручке возвращает значение по умолчанию.
// ---------------------------------------------------------------------------

namespace cui
{
using namespace juce;

namespace col
{
    static const Colour bg1     (0xff130b0d);
    static const Colour bg2     (0xff050304);
    static const Colour panel   (0xe6170d0f);
    static const Colour gold    (0xffb8923a);
    static const Colour goldDim (0xff6b4f2a);
    static const Colour bone    (0xffd9cfb6);
    static const Colour boneDim (0xff8c8270);
    static const Colour blood   (0xff8e1b1b);
    static const Colour bloodHi (0xffd0301f);
    static const Colour stone1  (0xff4d423a);
    static const Colour stone2  (0xff1b1514);
    static const Colour field   (0xff0b0607);
}

inline Font serif (float h, int style = Font::plain)
{
   #if JUCE_WINDOWS
    const String face = "Georgia";
   #else
    const String face = Font::getDefaultSerifFontName();
   #endif
    return Font (FontOptions (face, h, style));
}

struct CryptLookAndFeel : public LookAndFeel_V4
{
    CryptLookAndFeel()
    {
        setColour (Slider::textBoxTextColourId, col::bone);
        setColour (Slider::textBoxBackgroundColourId, col::field);
        setColour (Slider::textBoxOutlineColourId, col::goldDim);
        setColour (Slider::textBoxHighlightColourId, col::blood);
        setColour (Label::textColourId, col::bone);
        setColour (Label::textWhenEditingColourId, col::bone);
        setColour (Label::backgroundWhenEditingColourId, col::field);
        setColour (Label::outlineWhenEditingColourId, col::gold);
        setColour (TextEditor::backgroundColourId, col::field);
        setColour (TextEditor::textColourId, col::bone);
        setColour (TextEditor::highlightColourId, col::blood);
        setColour (TextEditor::highlightedTextColourId, col::bone);
        setColour (TextEditor::outlineColourId, col::goldDim);
        setColour (TextEditor::focusedOutlineColourId, col::gold);
        setColour (CaretComponent::caretColourId, col::bone);
        setColour (ComboBox::textColourId, col::bone);
        setColour (ComboBox::arrowColourId, col::gold);
        setColour (PopupMenu::backgroundColourId, Colour (0xff0e0809));
        setColour (PopupMenu::textColourId, col::bone);
        setColour (PopupMenu::highlightedBackgroundColourId, col::blood);
        setColour (PopupMenu::highlightedTextColourId, col::bone);
    }

    Font getComboBoxFont (ComboBox&) override { return serif (13.0f); }
    Font getPopupMenuFont() override          { return serif (14.0f); }

    Label* createSliderTextBox (Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (serif (13.0f));
        return l;
    }

    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                           float startA, float endA, Slider&) override
    {
        auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
        const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float ang = startA + pos * (endA - startA);
        const float trackR = r - 2.5f;

        Path track;
        track.addCentredArc (c.x, c.y, trackR, trackR, 0.0f, startA, endA, true);
        g.setColour (Colour (0xff261517));
        g.strokePath (track, PathStrokeType (4.5f, PathStrokeType::curved, PathStrokeType::rounded));

        Path val;
        val.addCentredArc (c.x, c.y, trackR, trackR, 0.0f, startA, ang, true);
        g.setColour (col::bloodHi.withAlpha (0.92f));
        g.strokePath (val, PathStrokeType (4.5f, PathStrokeType::curved, PathStrokeType::rounded));

        // каменный диск
        const float dr = r * 0.68f;
        g.setGradientFill (ColourGradient (col::stone1.brighter (0.25f), c.x - dr * 0.4f, c.y - dr * 0.5f,
                                           col::stone2, c.x + dr * 0.6f, c.y + dr * 0.7f, true));
        g.fillEllipse (c.x - dr, c.y - dr, dr * 2.0f, dr * 2.0f);
        g.setColour (col::gold.withAlpha (0.85f));
        g.drawEllipse (c.x - dr, c.y - dr, dr * 2.0f, dr * 2.0f, 1.3f);
        g.setColour (Colours::black.withAlpha (0.55f));
        g.drawEllipse (c.x - dr + 2.5f, c.y - dr + 2.5f, dr * 2.0f - 5.0f, dr * 2.0f - 5.0f, 1.0f);

        // указатель-насечка
        const float in = dr * 0.25f, out = dr * 0.9f;
        const Point<float> p1 (c.x + in * std::sin (ang),  c.y - in * std::cos (ang));
        const Point<float> p2 (c.x + out * std::sin (ang), c.y - out * std::cos (ang));
        g.setColour (col::bone);
        g.drawLine (p1.x, p1.y, p2.x, p2.y, 2.6f);
        g.setColour (col::gold);
        g.fillEllipse (p2.x - 2.0f, p2.y - 2.0f, 4.0f, 4.0f);
    }

    void drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box) override
    {
        const auto r = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
        g.setColour (col::field);
        g.fillRect (r);
        g.setColour (box.hasKeyboardFocus (true) ? col::gold : col::goldDim);
        g.drawRect (r, 1.0f);
        Path arrow;
        arrow.addTriangle ((float) w - 17.0f, h * 0.5f - 2.5f, (float) w - 8.0f, h * 0.5f - 2.5f,
                           (float) w - 12.5f, h * 0.5f + 3.0f);
        g.setColour (col::gold);
        g.fillPath (arrow);
    }
};

struct Section
{
    String title;
    std::vector<std::pair<String, String>> items; // id параметра, подпись
};
using Row = std::vector<Section>;

class CryptEditor : public AudioProcessorEditor
{
public:
    CryptEditor (AudioProcessor& p, AudioProcessorValueTreeState& apvts,
                 String title, String subtitle, std::vector<Row> rowsIn)
        : AudioProcessorEditor (p), proc (p), rows (std::move (rowsIn)),
          titleText (std::move (title)), subText (std::move (subtitle))
    {
        setLookAndFeel (&laf);

        for (auto& row : rows)
            for (auto& sec : row)
                for (auto& item : sec.items)
                {
                    auto cell = std::make_unique<Cell>();
                    cell->label.setText (item.second, dontSendNotification);
                    cell->label.setJustificationType (Justification::centred);
                    cell->label.setFont (serif (11.5f, Font::bold));
                    cell->label.setColour (Label::textColourId, col::boneDim);
                    cell->label.setInterceptsMouseClicks (false, false);
                    addAndMakeVisible (cell->label);

                    auto* param = apvts.getParameter (item.first);
                    jassert (param != nullptr);

                    if (auto* choice = dynamic_cast<AudioParameterChoice*> (param))
                    {
                        cell->isCombo = true;
                        cell->combo.addItemList (choice->choices, 1);
                        cell->ca = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, item.first, cell->combo);
                        addAndMakeVisible (cell->combo);
                    }
                    else
                    {
                        cell->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
                        cell->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 68, 18);
                        cell->slider.setTextBoxIsEditable (true);
                        cell->slider.setRotaryParameters (MathConstants<float>::pi * 1.2f,
                                                          MathConstants<float>::pi * 2.8f, true);
                        cell->sa = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (apvts, item.first, cell->slider);

                        // аккуратные числа под ручкой и разбор того, что вписал пользователь
                        const auto nr = param->getNormalisableRange();
                        const double span = (double) (nr.end - nr.start);
                        const int dec = dynamic_cast<AudioParameterInt*> (param) != nullptr ? 0
                                      : (span >= 1000.0 ? 0 : (span >= 60.0 ? 1 : 2));
                        cell->slider.textFromValueFunction = [dec] (double v) { return String (v, dec); };
                        cell->slider.valueFromTextFunction = [] (const String& t)
                        {
                            return t.retainCharacters ("-0123456789.,").replaceCharacter (',', '.').getDoubleValue();
                        };
                        cell->slider.updateText();
                        addAndMakeVisible (cell->slider);
                    }
                    cells.push_back (std::move (cell));
                }

        presetLabel.setText ("PRESET", dontSendNotification);
        presetLabel.setFont (serif (12.0f, Font::bold));
        presetLabel.setColour (Label::textColourId, col::gold);
        presetLabel.setJustificationType (Justification::centredRight);
        addAndMakeVisible (presetLabel);

        for (int i = 0; i < proc.getNumPrograms(); ++i)
            presetBox.addItem (proc.getProgramName (i), i + 1);
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
        presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
        addAndMakeVisible (presetBox);

        int maxW = 0;
        for (auto& row : rows) maxW = jmax (maxW, rowWidth (row));
        const int n = (int) rows.size();
        setSize (maxW + 2 * margin,
                 headerH + n * secH + (n - 1) * rowGap + margin + 22);
    }

    ~CryptEditor() override { setLookAndFeel (nullptr); }

    void paint (Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        const float w = bounds.getWidth(), h = bounds.getHeight();

        g.setGradientFill (ColourGradient (col::bg1, w * 0.5f, 0.0f, col::bg2, w * 0.5f, h, false));
        g.fillAll();
        g.setGradientFill (ColourGradient (Colours::transparentBlack, w * 0.5f, h * 0.5f,
                                           Colour (0xd0000000), 0.0f, 0.0f, true));
        g.fillAll();

        g.setColour (col::bone.withAlpha (0.035f));
        for (auto& p : specks) g.fillRect (p.x, p.y, 1.0f, 1.0f);

        // двойная рамка и ромбы по углам
        g.setColour (col::goldDim);
        g.drawRect (bounds.reduced (6.0f), 1.5f);
        g.setColour (col::blood.withAlpha (0.7f));
        g.drawRect (bounds.reduced (10.0f), 0.8f);
        for (auto pt : { Point<float> (6.0f, 6.0f), Point<float> (w - 6.0f, 6.0f),
                         Point<float> (6.0f, h - 6.0f), Point<float> (w - 6.0f, h - 6.0f) })
            diamond (g, pt.x, pt.y, 6.0f, col::gold);

        // заголовок
        auto titleFont = serif (34.0f, Font::bold).withExtraKerningFactor (0.12f);
        g.setFont (titleFont);
        g.setColour (col::blood);
        g.drawText (titleText, margin + 2, 14 + 2, 480, 40, Justification::centredLeft);
        g.setColour (col::bone);
        g.drawText (titleText, margin, 14, 480, 40, Justification::centredLeft);
        g.setFont (serif (13.0f, Font::italic));
        g.setColour (col::boneDim);
        g.drawText (subText, margin + 2, 54, 480, 18, Justification::centredLeft);

        // линия-разделитель с ромбом
        const float ly = (float) headerH - 12.0f;
        g.setGradientFill (ColourGradient (Colours::transparentBlack, (float) margin, ly,
                                           col::gold, w * 0.5f, ly, false));
        g.fillRect ((float) margin, ly, w * 0.5f - (float) margin, 1.2f);
        g.setGradientFill (ColourGradient (col::gold, w * 0.5f, ly,
                                           Colours::transparentBlack, w - (float) margin, ly, false));
        g.fillRect (w * 0.5f, ly, w * 0.5f - (float) margin, 1.2f);
        diamond (g, w * 0.5f, ly + 0.6f, 5.0f, col::bloodHi);

        // панели секций
        for (size_t i = 0; i < secRects.size(); ++i)
        {
            const auto r = secRects[i].toFloat();
            auto outer = chamfer (r, 9.0f);
            g.setColour (col::panel);
            g.fillPath (outer);
            g.setColour (col::goldDim);
            g.strokePath (outer, PathStrokeType (1.3f));
            g.setColour (col::blood.withAlpha (0.45f));
            g.strokePath (chamfer (r.reduced (4.0f), 6.0f), PathStrokeType (0.8f));

            g.setFont (serif (13.0f, Font::bold).withExtraKerningFactor (0.16f));
            g.setColour (col::gold);
            g.drawText (secTitles[i], secRects[i].withHeight (titleH).withTrimmedTop (6), Justification::centred);
            const float tx = r.getCentreX(), ty = r.getY() + (float) titleH - 3.0f;
            g.setColour (col::goldDim.withAlpha (0.6f));
            g.fillRect (r.getX() + 16.0f, ty, r.getWidth() - 32.0f, 1.0f);
            diamond (g, tx, ty + 0.5f, 3.2f, col::gold);
        }

        g.setFont (serif (11.0f, Font::italic));
        g.setColour (col::boneDim.withAlpha (0.8f));
        g.drawText ("click a number to type a value  -  double-click a knob to reset",
                    0, getHeight() - 26, getWidth(), 16, Justification::centred);
    }

    void resized() override
    {
        secRects.clear();
        secTitles.clear();
        int y = headerH;
        size_t idx = 0;
        for (auto& row : rows)
        {
            int x = (getWidth() - rowWidth (row)) / 2;
            for (auto& sec : row)
            {
                const int sw = (int) sec.items.size() * cellW + 2 * pad;
                secRects.push_back (Rectangle<int> (x, y, sw, secH));
                secTitles.push_back (sec.title);
                int cx = x + pad;
                const int top = y + titleH;
                for (size_t i = 0; i < sec.items.size(); ++i)
                {
                    auto& c = *cells[idx++];
                    c.label.setBounds (cx, top, cellW, 16);
                    if (c.isCombo) c.combo.setBounds (cx + 3, top + 36, cellW - 6, 26);
                    else           c.slider.setBounds (cx, top + 14, cellW, cellH - 14);
                    cx += cellW;
                }
                x += sw + secGap;
            }
            y += secH + rowGap;
        }

        presetBox.setBounds (getWidth() - margin - 230, 34, 230, 26);
        presetLabel.setBounds (getWidth() - margin - 230 - 70, 34, 64, 26);

        specks.clear();
        Random rnd (7);
        for (int i = 0; i < 700; ++i)
            specks.push_back ({ rnd.nextFloat() * (float) getWidth(), rnd.nextFloat() * (float) getHeight() });
    }

private:
    struct Cell
    {
        Label label;
        Slider slider;
        ComboBox combo;
        bool isCombo = false;
        std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> sa;
        std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> ca;
    };

    static constexpr int cellW = 80, cellH = 104, pad = 12, titleH = 26, secGap = 10, rowGap = 10,
                         margin = 22, headerH = 88;
    static constexpr int secH = titleH + cellH + pad;

    static int rowWidth (const Row& row)
    {
        int w = 0;
        for (auto& s : row) w += (int) s.items.size() * cellW + 2 * pad;
        return w + ((int) row.size() - 1) * secGap;
    }

    static void diamond (Graphics& g, float cx, float cy, float r, Colour c)
    {
        Path p;
        p.startNewSubPath (cx, cy - r);
        p.lineTo (cx + r, cy);
        p.lineTo (cx, cy + r);
        p.lineTo (cx - r, cy);
        p.closeSubPath();
        g.setColour (c);
        g.fillPath (p);
    }

    static Path chamfer (Rectangle<float> r, float c)
    {
        Path p;
        p.startNewSubPath (r.getX() + c, r.getY());
        p.lineTo (r.getRight() - c, r.getY());
        p.lineTo (r.getRight(), r.getY() + c);
        p.lineTo (r.getRight(), r.getBottom() - c);
        p.lineTo (r.getRight() - c, r.getBottom());
        p.lineTo (r.getX() + c, r.getBottom());
        p.lineTo (r.getX(), r.getBottom() - c);
        p.lineTo (r.getX(), r.getY() + c);
        p.closeSubPath();
        return p;
    }

    CryptLookAndFeel laf;
    AudioProcessor& proc;
    std::vector<Row> rows;
    String titleText, subText;
    std::vector<std::unique_ptr<Cell>> cells;
    std::vector<Rectangle<int>> secRects;
    std::vector<String> secTitles;
    std::vector<Point<float>> specks;
    ComboBox presetBox;
    Label presetLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CryptEditor)
};
} // namespace cui
