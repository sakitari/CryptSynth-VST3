#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <memory>

#ifdef CRYPT_HAS_FONTS
 #include <BinaryData.h>
#endif

// ---------------------------------------------------------------------------
//  Интерфейс "подземелье": каменная кладка, факелы, кованое железо, руны.
//  Под каждой ручкой есть число: кликни по нему, впиши значение, Enter.
//  Двойной клик по ручке возвращает значение по умолчанию.
// ---------------------------------------------------------------------------

namespace cui
{
using namespace juce;

namespace col
{
    static const Colour ember    (0xffff8a1f);
    static const Colour emberHi  (0xffffc36b);
    static const Colour emberDim (0xff7a3a10);
    static const Colour parch    (0xffe6dcc2);
    static const Colour parchDim (0xff9a917b);
    static const Colour bronze   (0xff8a6a3a);
    static const Colour bronzeHi (0xffc9a45c);
    static const Colour iron1    (0xff34363a);
    static const Colour iron2    (0xff17181a);
    static const Colour field    (0xff0a0908);
}

#ifdef CRYPT_HAS_FONTS
inline Typeface::Ptr cinzelFace()
{
    static Typeface::Ptr t = Typeface::createSystemTypefaceFor (BinaryData::Cinzel_ttf, BinaryData::Cinzel_ttfSize);
    return t;
}
inline Typeface::Ptr gothicFace()
{
    static Typeface::Ptr t = Typeface::createSystemTypefaceFor (BinaryData::PirataOne_ttf, BinaryData::PirataOne_ttfSize);
    return t;
}
inline Font cinzel (float h)  { return Font (FontOptions (cinzelFace()).withHeight (h)); }
inline Font gothic (float h)  { return Font (FontOptions (gothicFace()).withHeight (h)); }
#else
inline Font cinzel (float h)  { return Font (FontOptions (h)); }
inline Font gothic (float h)  { return Font (FontOptions (h)); }
#endif

inline float textWidth (const Font& f, const String& s)
{
    GlyphArrangement ga;
    ga.addLineOfText (f, s, 0.0f, 0.0f);
    return ga.getBoundingBox (0, -1, true).getWidth();
}

inline Path chamferPath (Rectangle<float> r, float c)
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

inline void rivet (Graphics& g, float cx, float cy, float r = 3.0f)
{
    g.setColour (Colours::black.withAlpha (0.7f));
    g.fillEllipse (cx - r - 0.5f, cy - r + 0.8f, r * 2.0f + 1.0f, r * 2.0f + 1.0f);
    g.setGradientFill (ColourGradient (Colour (0xff9a9ea5), cx - r * 0.5f, cy - r * 0.6f,
                                       Colour (0xff25272b), cx + r * 0.8f, cy + r * 0.9f, true));
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
}

// руны (старший футарк, упрощённо): набор отрезков в квадрате [-0.5..0.5]
inline void drawRune (Graphics& g, int idx, float cx, float cy, float h, Colour c, float thick = 1.4f)
{
    static const std::vector<std::vector<float>> runes = {
        { 0, -.5f, 0, .5f,   0, -.2f, .4f, -.5f,   0, .1f, .4f, -.2f },
        { -.3f, -.5f, -.3f, .5f,   -.3f, -.5f, .3f, -.2f,   .3f, -.2f, .3f, .5f },
        { 0, -.5f, 0, .5f,   0, -.25f, .35f, 0,   .35f, 0, 0, .25f },
        { 0, -.5f, 0, .5f,   0, -.5f, .35f, -.2f,   0, -.2f, .35f, .1f },
        { -.2f, -.5f, -.2f, .5f,   -.2f, -.5f, .3f, -.2f,   .3f, -.2f, -.2f, .05f,   -.2f, .05f, .3f, .5f },
        { .3f, -.4f, -.25f, 0,   -.25f, 0, .3f, .4f },
        { -.3f, -.5f, .3f, .5f,   .3f, -.5f, -.3f, .5f },
        { -.25f, -.5f, -.25f, .5f,   .25f, -.5f, .25f, .5f,   -.25f, -.15f, .25f, .15f },
        { 0, -.5f, 0, .5f },
        { .25f, -.5f, -.2f, -.1f,   -.2f, -.1f, .2f, .1f,   .2f, .1f, -.25f, .5f },
        { 0, -.5f, 0, .5f,   0, -.5f, -.3f, -.2f,   0, -.5f, .3f, -.2f },
        { -.2f, -.5f, -.2f, .5f,   -.2f, -.5f, .3f, -.2f,   .3f, -.2f, -.2f, .1f },
    };
    const auto& r = runes[(size_t) idx % runes.size()];
    g.setColour (c);
    for (size_t i = 0; i + 3 < r.size(); i += 4)
        g.drawLine (cx + r[i] * h, cy + r[i + 1] * h, cx + r[i + 2] * h, cy + r[i + 3] * h, thick);
}

struct CryptLookAndFeel : public LookAndFeel_V4
{
    CryptLookAndFeel()
    {
        setColour (Slider::textBoxTextColourId, col::parch);
        setColour (Slider::textBoxBackgroundColourId, col::field);
        setColour (Slider::textBoxOutlineColourId, Colour (0xff4b3f2d));
        setColour (Slider::textBoxHighlightColourId, col::emberDim);
        setColour (Label::textColourId, col::parch);
        setColour (Label::textWhenEditingColourId, col::parch);
        setColour (Label::backgroundWhenEditingColourId, col::field);
        setColour (Label::outlineWhenEditingColourId, col::ember);
        setColour (TextEditor::backgroundColourId, col::field);
        setColour (TextEditor::textColourId, col::parch);
        setColour (TextEditor::highlightColourId, col::emberDim);
        setColour (TextEditor::highlightedTextColourId, col::parch);
        setColour (TextEditor::outlineColourId, Colour (0xff4b3f2d));
        setColour (TextEditor::focusedOutlineColourId, col::ember);
        setColour (CaretComponent::caretColourId, col::emberHi);
        setColour (ComboBox::textColourId, col::parch);
        setColour (ComboBox::arrowColourId, col::ember);
        setColour (PopupMenu::backgroundColourId, Colour (0xff121110));
        setColour (PopupMenu::textColourId, col::parch);
        setColour (PopupMenu::highlightedBackgroundColourId, col::emberDim);
        setColour (PopupMenu::highlightedTextColourId, col::emberHi);
    }

    Font getComboBoxFont (ComboBox&) override { return cinzel (12.5f); }
    Font getPopupMenuFont() override          { return cinzel (13.0f); }

    Label* createSliderTextBox (Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (cinzel (12.5f));
        return l;
    }

    // кованая ручка с рунными насечками, "раскалённые" до текущего значения
    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                           float startA, float endA, Slider&) override
    {
        auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
        const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float ang = startA + pos * (endA - startA);

        const int ticks = 21;
        for (int i = 0; i < ticks; ++i)
        {
            const float f = (float) i / (float) (ticks - 1);
            const float a = startA + f * (endA - startA);
            const bool lit = f <= pos + 0.001f;
            const float in = r - 7.0f, out = r - 1.5f;
            const float s = std::sin (a), co = std::cos (a);
            if (lit)
            {
                g.setColour (col::ember.withAlpha (0.28f));
                g.drawLine (c.x + in * s, c.y - in * co, c.x + out * s, c.y - out * co, 4.5f);
            }
            g.setColour (lit ? col::emberHi : Colour (0xff3b3a38));
            g.drawLine (c.x + in * s, c.y - in * co, c.x + out * s, c.y - out * co, lit ? 1.9f : 1.5f);
        }

        const float br = r - 10.0f;
        g.setColour (Colours::black.withAlpha (0.65f));
        g.fillEllipse (c.x - br - 1.0f, c.y - br + 2.0f, br * 2.0f + 2.0f, br * 2.0f + 2.0f);
        g.setGradientFill (ColourGradient (Colour (0xff9aa0a8), c.x - br * 0.55f, c.y - br * 0.75f,
                                           Colour (0xff141517), c.x + br * 0.7f, c.y + br * 0.95f, true));
        g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);

        // насечки по ободу
        g.setColour (Colours::black.withAlpha (0.55f));
        for (int i = 0; i < 30; ++i)
        {
            const float a = (float) i * MathConstants<float>::twoPi / 30.0f;
            const float s = std::sin (a), co = std::cos (a);
            g.drawLine (c.x + (br - 3.2f) * s, c.y - (br - 3.2f) * co, c.x + br * s, c.y - br * co, 1.3f);
        }
        g.setColour (Colours::white.withAlpha (0.28f));
        g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.0f);

        // вогнутая шляпка
        const float cr = br * 0.62f;
        g.setGradientFill (ColourGradient (Colour (0xff17181b), c.x - cr * 0.4f, c.y - cr * 0.55f,
                                           Colour (0xff50545b), c.x + cr * 0.6f, c.y + cr * 0.85f, true));
        g.fillEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f);
        g.setColour (Colours::black.withAlpha (0.7f));
        g.drawEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f, 1.1f);

        // указатель: вырезанная канавка с раскалённой вставкой
        const float s = std::sin (ang), co = std::cos (ang);
        const float i0 = cr * 0.25f, i1 = br * 0.93f;
        g.setColour (Colours::black.withAlpha (0.85f));
        g.drawLine (c.x + i0 * s, c.y - i0 * co, c.x + i1 * s, c.y - i1 * co, 4.2f);
        g.setColour (col::ember.withAlpha (0.35f));
        g.drawLine (c.x + i0 * s, c.y - i0 * co, c.x + i1 * s, c.y - i1 * co, 3.6f);
        g.setColour (col::emberHi);
        g.drawLine (c.x + i0 * s, c.y - i0 * co, c.x + i1 * s, c.y - i1 * co, 1.7f);
    }

    void drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box) override
    {
        const auto r = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
        g.setGradientFill (ColourGradient (Colour (0xff1d1c1b), 0.0f, 0.0f, Colour (0xff0b0a09), 0.0f, (float) h, false));
        g.fillPath (chamferPath (r, 4.0f));
        g.setColour (box.hasKeyboardFocus (true) ? col::ember : col::bronze);
        g.strokePath (chamferPath (r, 4.0f), PathStrokeType (1.2f));
        Path arrow;
        arrow.addTriangle ((float) w - 18.0f, h * 0.5f - 2.5f, (float) w - 9.0f, h * 0.5f - 2.5f,
                           (float) w - 13.5f, h * 0.5f + 3.0f);
        g.setColour (col::ember);
        g.fillPath (arrow);
    }

    // каменные таблички для выбора барабана
    void drawButtonBackground (Graphics& g, Button& b, const Colour&, bool hl, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (1.5f);
        const bool on = b.getToggleState();
        const auto p = chamferPath (r, 7.0f);
        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillPath (p, AffineTransform::translation (0.0f, 2.5f));
        g.setGradientFill (ColourGradient (on ? Colour (0xff53402e) : Colour (0xff414245), r.getX(), r.getY(),
                                           on ? Colour (0xff22170f) : Colour (0xff18191b), r.getX(), r.getBottom(), false));
        g.fillPath (p);
        g.setColour (Colours::white.withAlpha (on ? 0.10f : 0.12f));
        g.drawLine (r.getX() + 7.0f, r.getY() + 1.0f, r.getRight() - 7.0f, r.getY() + 1.0f, 1.0f);
        if (on)
        {
            g.setColour (col::ember.withAlpha (0.20f));
            g.strokePath (p, PathStrokeType (6.0f));
        }
        g.setColour (on ? col::ember : (hl || down ? col::bronzeHi : Colour (0xff08090a)));
        g.strokePath (p, PathStrokeType (on ? 1.6f : 1.3f));
    }

    void drawButtonText (Graphics& g, TextButton& b, bool, bool) override
    {
        const bool on = b.getToggleState();
        g.setFont (cinzel (13.5f).withExtraKerningFactor (0.08f));
        g.setColour (Colours::black.withAlpha (0.8f));
        g.drawText (b.getButtonText(), b.getLocalBounds().translated (0, 1), Justification::centred);
        g.setColour (on ? col::emberHi : col::parchDim);
        g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
    }
};

struct Section
{
    String title;
    std::vector<std::pair<String, String>> items; // id параметра, подпись
};
using Row = std::vector<Section>;
struct Page
{
    String name;
    std::vector<Row> rows;
};

class CryptEditor : public AudioProcessorEditor
{
public:
    CryptEditor (AudioProcessor& p, AudioProcessorValueTreeState& apvts,
                 String title, String subtitle, std::vector<Page> pagesIn, std::vector<Row> globalIn = {})
        : AudioProcessorEditor (p), proc (p), pages (std::move (pagesIn)), globalRows (std::move (globalIn)),
          titleText (std::move (title)), subText (std::move (subtitle))
    {
        setLookAndFeel (&laf);
        pageCells.resize (pages.size());

        for (size_t pi = 0; pi < pages.size(); ++pi)
            for (auto& row : pages[pi].rows)
                for (auto& sec : row)
                    for (auto& item : sec.items)
                        pageCells[pi].push_back (makeCell (apvts, item.first, item.second));
        for (auto& row : globalRows)
            for (auto& sec : row)
                for (auto& item : sec.items)
                    globalCells.push_back (makeCell (apvts, item.first, item.second));

        if (pages.size() > 1)
            for (size_t i = 0; i < pages.size(); ++i)
            {
                auto b = std::make_unique<TextButton> (pages[i].name);
                b->setClickingTogglesState (true);
                b->setRadioGroupId (1001);
                b->onClick = [this, i] { selectPage ((int) i); };
                addAndMakeVisible (*b);
                pads.push_back (std::move (b));
            }

        presetLabel.setText ("PRESET", dontSendNotification);
        presetLabel.setFont (cinzel (12.0f).withExtraKerningFactor (0.12f));
        presetLabel.setColour (Label::textColourId, col::bronzeHi);
        presetLabel.setJustificationType (Justification::centredRight);
        addAndMakeVisible (presetLabel);

        for (int i = 0; i < proc.getNumPrograms(); ++i)
            presetBox.addItem (proc.getProgramName (i), i + 1);
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
        presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
        addAndMakeVisible (presetBox);

        // размер окна: самая широкая строка и самая высокая страница
        int maxW = pages.size() > 1 ? (int) pages.size() * 72 + ((int) pages.size() - 1) * padGap : 0;
        int maxPageH = 0;
        for (auto& pg : pages)
        {
            for (auto& row : pg.rows) maxW = jmax (maxW, rowWidth (row));
            maxPageH = jmax (maxPageH, (int) pg.rows.size() * (secH + rowGap));
        }
        for (auto& row : globalRows) maxW = jmax (maxW, rowWidth (row));
        const int bodyH = maxPageH + (int) globalRows.size() * (secH + rowGap);
        setSize (maxW + 2 * margin, headerH + (pages.size() > 1 ? padH + 12 : 0) + bodyH + 34);

        curPage = 0;
        if (! pads.empty()) pads[0]->setToggleState (true, dontSendNotification);
        updateVisibility();
    }

    ~CryptEditor() override { setLookAndFeel (nullptr); }

    void selectPage (int i)
    {
        curPage = jlimit (0, (int) pages.size() - 1, i);
        if (curPage < (int) pads.size()) pads[(size_t) curPage]->setToggleState (true, dontSendNotification);
        updateVisibility();
        resized();
        repaint();
    }

    void paint (Graphics& g) override
    {
        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.drawImage (bg, 0, 0, getWidth(), getHeight(), 0, 0, bg.getWidth(), bg.getHeight());

        const float w = (float) getWidth();

        // заголовок: готика с тёплым свечением от факелов
        g.setFont (gothic (60.0f));
        const Rectangle<int> tr (0, 6, getWidth(), 66);
        g.setColour (Colours::black.withAlpha (0.85f));
        g.drawText (titleText, tr.translated (0, 4), Justification::centred);
        for (auto o : { Point<int> (-2, 0), Point<int> (2, 0), Point<int> (0, -2), Point<int> (0, 2) })
        {
            g.setColour (col::ember.withAlpha (0.10f));
            g.drawText (titleText, tr.translated (o.x, o.y), Justification::centred);
        }
        g.setGradientFill (ColourGradient (Colour (0xfff4ecd6), 0.0f, 14.0f, Colour (0xff9d9277), 0.0f, 66.0f, false));
        g.drawText (titleText, tr, Justification::centred);

        g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.72f), 0.0f, 62.0f,
                                           Colours::transparentBlack, 0.0f, (float) headerH + 4.0f, false));
        g.fillRect (6.0f, 62.0f, w - 12.0f, (float) headerH - 56.0f);
        g.setFont (cinzel (12.0f).withExtraKerningFactor (0.18f));
        g.setColour (col::parch.withAlpha (0.85f));
        g.drawText (subText.toUpperCase(), 0, 72, getWidth(), 18, Justification::centred);

        // линия с рунами под шапкой
        const float ly = (float) headerH - 12.0f;
        g.setColour (col::bronze.withAlpha (0.55f));
        g.fillRect (margin + 6.0f, ly, w - 2.0f * (margin + 6.0f), 1.2f);
        const int nr = 11;
        g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.7f), w * 0.5f, ly, Colours::transparentBlack, w * 0.5f + 150.0f, ly, true));
        g.fillRect (w * 0.5f - 150.0f, ly - 14.0f, 300.0f, 28.0f);
        for (int i = 0; i < nr; ++i)
            drawRune (g, i + 3, w * 0.5f - 110.0f + (float) i * 22.0f, ly + 0.5f, 13.0f, col::ember.withAlpha (0.75f), 1.5f);

        // панели
        for (size_t i = 0; i < secRects.size(); ++i)
            drawPlate (g, secRects[i].toFloat(), secTitles[i]);

        g.setFont (cinzel (10.5f).withExtraKerningFactor (0.08f));
        g.setColour (col::parchDim.withAlpha (0.75f));
        g.drawText ("CLICK A NUMBER TO TYPE A VALUE   -   DOUBLE-CLICK A KNOB TO RESET",
                    0, getHeight() - 24, getWidth(), 14, Justification::centred);
    }

    void resized() override
    {
        buildBackground();

        secRects.clear();
        secTitles.clear();
        int y = headerH;

        if (! pads.empty())
        {
            const int n = (int) pads.size();
            const int totalW = getWidth() - 2 * margin;
            const int bw = (totalW - (n - 1) * padGap) / n;
            for (int i = 0; i < n; ++i)
                pads[(size_t) i]->setBounds (margin + i * (bw + padGap), y, bw, padH);
            y += padH + 12;
        }

        if (curPage >= 0 && curPage < (int) pages.size())
        {
            size_t pi = 0;
            for (auto& row : pages[(size_t) curPage].rows)
            {
                layoutRow (row, pageCells[(size_t) curPage], pi, y);
                y += secH + rowGap;
            }
        }
        size_t gi = 0;
        for (auto& row : globalRows)
        {
            layoutRow (row, globalCells, gi, y);
            y += secH + rowGap;
        }

        presetBox.setBounds (getWidth() / 2 - 60, 98, 240, 26);
        presetLabel.setBounds (getWidth() / 2 - 60 - 80, 98, 74, 26);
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

    static constexpr int cellW = 82, cellH = 100, pad = 12, titleH = 30, secGap = 10, rowGap = 10,
                         margin = 24, headerH = 140, padH = 44, padGap = 8;
    static constexpr int secH = titleH + cellH + 8;

    std::unique_ptr<Cell> makeCell (AudioProcessorValueTreeState& apvts, const String& id, const String& labelText)
    {
        auto cell = std::make_unique<Cell>();
        cell->label.setText (labelText, dontSendNotification);
        cell->label.setJustificationType (Justification::centred);
        cell->label.setFont (cinzel (11.0f).withExtraKerningFactor (0.08f));
        cell->label.setColour (Label::textColourId, col::parchDim);
        cell->label.setInterceptsMouseClicks (false, false);
        addChildComponent (cell->label);

        auto* param = apvts.getParameter (id);
        jassert (param != nullptr);

        if (auto* choice = dynamic_cast<AudioParameterChoice*> (param))
        {
            cell->isCombo = true;
            cell->combo.addItemList (choice->choices, 1);
            cell->ca = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, id, cell->combo);
            addChildComponent (cell->combo);
        }
        else
        {
            cell->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
            cell->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 70, 18);
            cell->slider.setTextBoxIsEditable (true);
            cell->slider.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
            cell->sa = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (apvts, id, cell->slider);

            // аккуратные числа и разбор того, что вписал пользователь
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
            addChildComponent (cell->slider);
        }
        return cell;
    }

    void updateVisibility()
    {
        auto show = [] (std::vector<std::unique_ptr<Cell>>& v, bool on)
        {
            for (auto& c : v)
            {
                c->label.setVisible (on);
                c->combo.setVisible (on && c->isCombo);
                c->slider.setVisible (on && ! c->isCombo);
            }
        };
        for (size_t i = 0; i < pageCells.size(); ++i) show (pageCells[i], (int) i == curPage);
        show (globalCells, true);
    }

    void layoutRow (const Row& row, std::vector<std::unique_ptr<Cell>>& cells, size_t& idx, int y)
    {
        int x = (getWidth() - rowWidth (row)) / 2;
        for (auto& sec : row)
        {
            const int sw = sectionWidth (sec);
            secRects.push_back (Rectangle<int> (x, y, sw, secH));
            secTitles.push_back (sec.title);
            int cx = x + (sw - (int) sec.items.size() * cellW) / 2;
            const int top = y + titleH;
            for (size_t i = 0; i < sec.items.size(); ++i)
            {
                auto& c = *cells[idx++];
                c.label.setBounds (cx, top, cellW, 14);
                if (c.isCombo) c.combo.setBounds (cx + 4, top + 34, cellW - 8, 26);
                else           c.slider.setBounds (cx, top + 12, cellW, cellH - 12);
                cx += cellW;
            }
            x += sw + secGap;
        }
    }

    static int sectionWidth (const Section& sec)
    {
        const int cells = (int) sec.items.size() * cellW + 2 * pad;
        const int plaque = (int) textWidth (cinzel (12.5f).withExtraKerningFactor (0.2f), sec.title) + 34 + 24;
        return jmax (cells, plaque);
    }

    static int rowWidth (const Row& row)
    {
        int w = 0;
        for (auto& s : row) w += sectionWidth (s);
        return w + ((int) row.size() - 1) * secGap;
    }

    // кованая железная плита с заклёпками и табличкой-названием
    void drawPlate (Graphics& g, Rectangle<float> r, const String& title) const
    {
        const auto p = chamferPath (r, 6.0f);
        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillPath (p, AffineTransform::translation (0.0f, 4.0f));
        g.setGradientFill (ColourGradient (col::iron1, r.getX(), r.getY(), col::iron2, r.getX(), r.getBottom(), false));
        g.fillPath (p);

        Random rnd (title.hashCode());
        for (int i = 0; i < 46; ++i)       // шлифовка металла
        {
            g.setColour (Colours::white.withAlpha (0.015f + rnd.nextFloat() * 0.03f));
            g.fillRect (r.getX() + 3.0f, r.getY() + 3.0f + rnd.nextFloat() * (r.getHeight() - 6.0f), r.getWidth() - 6.0f, 1.0f);
        }
        // углубление под ручки
        const auto well = Rectangle<float> (r.getX() + 7.0f, r.getY() + (float) titleH - 4.0f,
                                            r.getWidth() - 14.0f, r.getHeight() - (float) titleH - 3.0f);
        g.setColour (Colours::black.withAlpha (0.32f));
        g.fillRoundedRectangle (well, 3.0f);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawRoundedRectangle (well, 3.0f, 1.0f);
        g.setColour (Colours::white.withAlpha (0.05f));
        g.drawLine (well.getX() + 3.0f, well.getBottom() + 0.5f, well.getRight() - 3.0f, well.getBottom() + 0.5f, 1.0f);

        // фаски
        g.setColour (Colours::white.withAlpha (0.16f));
        g.drawLine (r.getX() + 6.0f, r.getY() + 1.0f, r.getRight() - 6.0f, r.getY() + 1.0f, 1.0f);
        g.drawLine (r.getX() + 1.0f, r.getY() + 6.0f, r.getX() + 1.0f, r.getBottom() - 6.0f, 1.0f);
        g.setColour (Colours::black.withAlpha (0.6f));
        g.drawLine (r.getX() + 6.0f, r.getBottom() - 1.0f, r.getRight() - 6.0f, r.getBottom() - 1.0f, 1.2f);
        g.drawLine (r.getRight() - 1.0f, r.getY() + 6.0f, r.getRight() - 1.0f, r.getBottom() - 6.0f, 1.2f);
        g.setColour (Colour (0xff060606));
        g.strokePath (p, PathStrokeType (1.6f));

        rivet (g, r.getX() + 9.0f, r.getY() + 9.0f);
        rivet (g, r.getRight() - 9.0f, r.getY() + 9.0f);
        rivet (g, r.getX() + 9.0f, r.getBottom() - 9.0f);
        rivet (g, r.getRight() - 9.0f, r.getBottom() - 9.0f);

        // табличка с названием
        const auto font = cinzel (12.5f).withExtraKerningFactor (0.2f);
        const float tw = textWidth (font, title) + 34.0f;
        const auto tag = Rectangle<float> (r.getCentreX() - tw * 0.5f, r.getY() + 5.0f, tw, 20.0f);
        const auto tp = chamferPath (tag, 4.0f);
        g.setGradientFill (ColourGradient (Colour (0xff2a1d12), tag.getX(), tag.getY(), Colour (0xff0d0806), tag.getX(), tag.getBottom(), false));
        g.fillPath (tp);
        g.setColour (col::bronze);
        g.strokePath (tp, PathStrokeType (1.2f));
        g.setFont (font);
        g.setColour (Colours::black.withAlpha (0.8f));
        g.drawText (title, tag.translated (0.0f, 1.0f).toNearestInt(), Justification::centred);
        g.setColour (col::bronzeHi);
        g.drawText (title, tag.toNearestInt(), Justification::centred);
    }

    // ---- процедурная кирпичная кладка (шум, SDF кирпичей, освещение) ----
    static inline float hash2 (int x, int y, int seed)
    {
        uint32 h = (uint32) x * 374761393u + (uint32) y * 668265263u + (uint32) seed * 2246822519u;
        h = (h ^ (h >> 13)) * 1274126177u;
        h ^= h >> 16;
        return (float) (h & 0xffffffu) / 16777216.0f;
    }

    static float vnoise (float x, float y, int seed)
    {
        const int xi = (int) std::floor (x), yi = (int) std::floor (y);
        float fx = x - (float) xi, fy = y - (float) yi;
        fx = fx * fx * (3.0f - 2.0f * fx);
        fy = fy * fy * (3.0f - 2.0f * fy);
        const float a = hash2 (xi, yi, seed),     b = hash2 (xi + 1, yi, seed);
        const float c = hash2 (xi, yi + 1, seed), d = hash2 (xi + 1, yi + 1, seed);
        return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
    }

    static float fbm3 (float x, float y, int seed)
    {
        return 0.5714f * vnoise (x, y, seed) + 0.2857f * vnoise (x * 2.0f, y * 2.0f, seed + 1)
             + 0.1429f * vnoise (x * 4.0f, y * 4.0f, seed + 2);
    }

    void buildBackground()
    {
        const int w = getWidth(), h = getHeight();
        if (w <= 0 || h <= 0) return;
        if (bg.isValid() && bgW == w && bgH == h) return;
        bgW = w; bgH = h;

        const float sc = 2.0f;
        const int pw = (int) ((float) w * sc), ph = (int) ((float) h * sc);
        bg = Image (Image::ARGB, pw, ph, true);

        const float brickW = 118.0f, brickH = 36.0f, mortar = 4.6f;
        {
            Image::BitmapData bd (bg, Image::BitmapData::writeOnly);
            for (int py = 0; py < ph; ++py)
            {
                auto* line = (PixelARGB*) bd.getLinePointer (py);
                const float y = (float) py / sc;
                for (int px = 0; px < pw; ++px)
                {
                    const float x = (float) px / sc;

                    // кладка вперевязку: каждый второй ряд сдвинут на пол-кирпича
                    const int row = (int) std::floor (y / brickH);
                    const float gx = x + ((row & 1) ? brickW * 0.5f : 0.0f);
                    const int col = (int) std::floor (gx / brickW);
                    const float lx = gx - (float) col * brickW;
                    const float ly = y - (float) row * brickH;

                    // неровные, чуть "сколотые" края и скруглённые углы
                    const float wx = (vnoise (x * 0.09f, y * 0.09f, 11) - 0.5f) * 3.4f;
                    const float wy = (vnoise (x * 0.09f + 40.0f, y * 0.09f, 17) - 0.5f) * 3.4f;
                    const float hx = brickW * 0.5f - mortar * 0.5f, hy = brickH * 0.5f - mortar * 0.5f, rr = 2.8f;
                    const float qx = std::abs (lx - brickW * 0.5f + wx) - (hx - rr);
                    const float qy = std::abs (ly - brickH * 0.5f + wy) - (hy - rr);
                    const float ox = jmax (qx, 0.0f), oy = jmax (qy, 0.0f);
                    const float dist = std::sqrt (ox * ox + oy * oy) + jmin (jmax (qx, qy), 0.0f) - rr;

                    float r, g, b;
                    if (dist < 0.0f)
                    {
                        // цвет кирпича: красно-коричневый, изредка закопчённый или серый камень
                        const float h1 = hash2 (col, row, 3), h2 = hash2 (col, row, 4), h3 = hash2 (col, row, 5);
                        float br = 0.20f + h1 * 0.24f;
                        float cr = 0.50f + h2 * 0.16f, cg = 0.30f + h2 * 0.09f, cb = 0.24f + h2 * 0.07f;
                        if (h3 > 0.93f)      { cr = 0.46f; cg = 0.45f; cb = 0.44f; br *= 0.9f; }   // серый камень
                        else if (h3 < 0.10f) { br *= 0.55f; }                                       // копоть

                        const float big   = fbm3 (x * 0.04f, y * 0.04f, 21);   // пятна обжига
                        const float grain = vnoise (x * 1.1f, y * 1.1f, 31);    // зерно глины
                        const float fine  = hash2 (px, py, 41);                 // пиксельный шум
                        const float pore  = jlimit (0.0f, 1.0f, (vnoise (x * 0.6f, y * 0.6f, 51) - 0.74f) / 0.12f);
                        const float tone  = (0.62f + 0.76f * big) * (0.86f + 0.28f * grain)
                                          * (0.94f + 0.12f * fine) * (1.0f - 0.45f * pore);

                        // фаска: свет сверху-слева, грани сверху светлее, снизу темнее
                        const float e = jlimit (0.0f, 1.0f, 1.0f + dist / 3.5f);
                        float nx = 0.0f, ny = 0.0f;
                        if (qx > qy) nx = (lx + wx < brickW * 0.5f) ? -1.0f : 1.0f;
                        else         ny = (ly + wy < brickH * 0.5f) ? -1.0f : 1.0f;
                        const float shade = (1.0f - (nx * 0.5f + ny * 0.7f) * e * 0.7f) * (1.0f - 0.18f * e);

                        const float k = br * 1.9f * tone * shade;
                        r = cr * k * (1.0f + (grain - 0.5f) * 0.16f);
                        g = cg * k * (1.0f + (big - 0.5f) * 0.10f);
                        b = cb * k;
                    }
                    else
                    {
                        // цементный шов: песчаное зерно и тень у кирпича
                        const float mg  = vnoise (x * 0.85f, y * 0.85f, 61);
                        const float mgb = fbm3 (x * 0.2f, y * 0.2f, 62);
                        const float m   = (0.55f + 0.5f * mg) * (0.7f + 0.6f * mgb) * (0.9f + 0.2f * hash2 (px, py, 63));
                        const float ao  = 1.0f - 0.7f * std::exp (-dist / 1.3f);
                        r = 0.27f * m * ao; g = 0.25f * m * ao; b = 0.215f * m * ao;
                    }

                    // подтёки сырости и копоть к низу
                    const float wet = jlimit (0.0f, 1.0f, (vnoise (x * 0.028f, y * 0.0028f, 71) - 0.55f) / 0.25f);
                    r *= 1.0f - 0.45f * wet; g *= 1.0f - 0.32f * wet; b *= 1.0f - 0.40f * wet;
                    const float grime = 1.0f - 0.28f * jlimit (0.0f, 1.0f, (y / (float) h - 0.5f) / 0.5f);

                    // общий свет: мягкий, сверху по центру, затемнение к краям; шапка темнее для читаемости
                    const float dx = (x - (float) w * 0.5f) / ((float) w * 0.75f);
                    const float dy = (y - (float) h * 0.05f) / ((float) h * 0.95f);
                    const float light = jlimit (0.22f, 1.0f, 1.12f - 0.8f * std::sqrt (dx * dx + dy * dy));
                    const float header = 1.0f - 0.42f * jmax (0.0f, 1.0f - y / (float) headerH);
                    const float f = light * grime * header * 0.92f;

                    line[px].setARGB (255,
                                      (uint8) jlimit (0, 255, (int) (r * f * 255.0f)),
                                      (uint8) jlimit (0, 255, (int) (g * f * 255.0f)),
                                      (uint8) jlimit (0, 255, (int) (b * f * 255.0f)));
                }
            }
        }

        Graphics gr (bg);
        gr.addTransform (AffineTransform::scale (sc));
        Random rnd (1337);

        // трещины: тёмная линия и светлая кромка рядом
        for (int k = 0; k < 6; ++k)
        {
            Path crack;
            float cx = rnd.nextFloat() * (float) w, cy = rnd.nextFloat() * (float) h * 0.8f;
            crack.startNewSubPath (cx, cy);
            for (int st = 0; st < 9; ++st)
            {
                cx += (rnd.nextFloat() - 0.5f) * 22.0f;
                cy += 4.0f + rnd.nextFloat() * 14.0f;
                crack.lineTo (cx, cy);
            }
            gr.setColour (Colours::white.withAlpha (0.10f));
            gr.strokePath (crack, PathStrokeType (1.0f), AffineTransform::translation (1.0f, 1.0f));
            gr.setColour (Colours::black.withAlpha (0.75f));
            gr.strokePath (crack, PathStrokeType (1.1f));
        }

        // двойная железная рама по краю окна
        const auto full = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h);
        gr.setColour (Colour (0xff050505));
        gr.drawRect (full.reduced (1.0f), 3.0f);
        gr.setColour (Colour (0xff3a3c40));
        gr.drawRect (full.reduced (4.5f), 1.2f);
        for (auto pt : { Point<float> (10.0f, 10.0f), Point<float> ((float) w - 10.0f, 10.0f),
                         Point<float> (10.0f, (float) h - 10.0f), Point<float> ((float) w - 10.0f, (float) h - 10.0f) })
            rivet (gr, pt.x, pt.y, 3.5f);
    }

    CryptLookAndFeel laf;
    AudioProcessor& proc;
    std::vector<Page> pages;
    std::vector<Row> globalRows;
    String titleText, subText;
    std::vector<std::vector<std::unique_ptr<Cell>>> pageCells;
    std::vector<std::unique_ptr<Cell>> globalCells;
    std::vector<std::unique_ptr<TextButton>> pads;
    std::vector<Rectangle<int>> secRects;
    std::vector<String> secTitles;
    ComboBox presetBox;
    Label presetLabel;
    Image bg;
    int bgW = 0, bgH = 0, curPage = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CryptEditor)
};
} // namespace cui
