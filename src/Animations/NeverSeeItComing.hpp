#include "BaseAnimation.hpp"

// "You'll Never See It Coming": a lyric-style text animation built only with labels.
// Positions and timings were measured from the reference video (1920x1080, 24 FPS),
// so everything below is written in "video pixels" and converted to screen points.
// The song ("Last Surprise") is bundled as resources/sounds/last-surprise.mp3.
// The video used a ~4% sped-up version of it, so the measured timings are stretched
// by SONG_STRETCH to stay in sync with the original-speed song.
// When the animation ends, the player respawns.
class NeverSeeItComing : public BaseAnimation {

private:

    static constexpr float VIDEO_W = 1920.f;
    static constexpr float VIDEO_H = 1080.f;
    static constexpr float MID_Y = 518.f; // vertical center of the mid-screen text, in video px
    static constexpr float SONG_STRETCH = 1.04f; // original song length / video song length

    float m_k = 1.f; // video px -> screen points
    float m_offsetX = 0.f;
    float m_offsetY = 0.f;
    float m_textScale = 1.f;
    float m_elapsed = 0.f;

    std::vector<CCLabelBMFont*> m_labels;

    std::array<CCLabelBMFont*, 4> m_stack = {}; // YOU'LL / NEVER / SEE / IT
    std::array<CCLabelBMFont*, 3> m_thatMyMind = {}; // THAT -> THAT MY -> THAT MY MIND
    std::array<CCLabelBMFont*, 4> m_timeItsHitYou = {}; // TIME -> ... -> TIME IT'S HIT YOU

    CCLabelBMFont* m_coming = nullptr;
    CCLabelBMFont* m_youll = nullptr;
    CCLabelBMFont* m_see = nullptr;
    CCLabelBMFont* m_is = nullptr;
    CCLabelBMFont* m_tooFast = nullptr;
    CCLabelBMFont* m_forEyes = nullptr;
    CCLabelBMFont* m_youreDone = nullptr;
    CCLabelBMFont* m_by = nullptr;
    CCLabelBMFont* m_the = nullptr;
    CCLabelBMFont* m_lastSurprise = nullptr;

    static float progress(float t, float from, float to) {
        return std::clamp((t - from) / (to - from), 0.f, 1.f);
    }

    static float easeOut(float p) {
        return 1.f - (1.f - p) * (1.f - p);
    }

    static std::string repeat(char c, int count) {
        return std::string(count, c);
    }

    CCLabelBMFont* makeLabel(const std::string& text, float scale, bool leftAligned) {
        CCLabelBMFont* lbl = CCLabelBMFont::create(text.c_str(), "merriweather.fnt"_spr);
        lbl->setColor({0, 0, 0});
        lbl->setScale(scale);
        lbl->setAnchorPoint({leftAligned ? 0.f : 0.5f, 0.5f});
        lbl->setVisible(false);

        addChild(lbl);
        m_labels.push_back(lbl);

        return lbl;
    }

    // x is the left edge for left-aligned labels and the center for centered ones.
    void place(CCLabelBMFont* lbl, float x, float y, float opacity = 1.f) {
        if (opacity <= 0.f) return;

        lbl->setVisible(true);
        lbl->setPosition({m_offsetX + x * m_k, m_size.height - (m_offsetY + y * m_k)});
        lbl->setOpacity(static_cast<GLubyte>(std::clamp(opacity, 0.f, 1.f) * 255.f));
    }

    // Moves a label from off the right edge until it fully leaves through the left edge.
    void scroll(CCLabelBMFont* lbl, float t, float from, float to) {
        if (t < from || t > to) return;

        float width = lbl->getContentSize().width * lbl->getScale() / m_k;

        place(lbl, VIDEO_W + (-width - VIDEO_W) * progress(t, from, to), MID_Y);
    }

    void update(float dt) override {
        m_elapsed += dt * m_speed;

        float t = m_elapsed / SONG_STRETCH; // time on the video's timeline

        for (CCLabelBMFont* lbl : m_labels)
            lbl->setVisible(false);

        // YOU'LL / NEVER / SEE / IT stacked on the top left
        const float stackTimes[] = {0.04f, 0.29f, 0.58f, 0.92f};

        if (t < 1.125f)
            for (int i = 0; i < 4; i++)
                if (t >= stackTimes[i])
                    place(m_stack[i], 120.f, 154.f + 211.f * i);

        // COMIIIIII...NNGG scrolling right to left
        scroll(m_coming, t, 1.44f, 4.29f);

        // YOU'LL, then SEE fading out
        if (t >= 4.625f && t < 4.9f)
            place(m_youll, 954.f, MID_Y);

        if (t >= 4.9f && t < 5.71f)
            place(m_see, 960.f, MID_Y, 1.f - progress(t, 5.23f, 5.71f));

        // THAT MY MIND, word by word
        if (t >= 5.75f && t < 6.35f)
            place(m_thatMyMind[t < 5.96f ? 0 : t < 6.17f ? 1 : 2], 428.f, MID_Y);

        // IS fading out
        if (t >= 6.35f && t < 6.83f)
            place(m_is, 960.f, MID_Y, 1.f - progress(t, 6.35f, 6.83f));

        // TOO FAST slides up from the bottom, then fades
        if (t >= 6.875f && t < 7.25f)
            place(m_tooFast, 958.f, 1130.f + (MID_Y - 1130.f) * easeOut(progress(t, 6.875f, 7.04f)), 1.f - progress(t, 7.04f, 7.25f));

        // FOR EYES falls from the top, then fades
        if (t >= 7.5f && t < 8.75f)
            place(m_forEyes, 958.f, -60.f + (MID_Y + 60.f) * progress(t, 7.5f, 8.25f), 1.f - progress(t, 8.27f, 8.75f));

        // YOU'RE DONE IIIIII...NNN scrolling right to left
        scroll(m_youreDone, t, 8.98f, 12.08f);

        // BY, then THE fading out
        if (t >= 12.27f && t < 12.56f)
            place(m_by, 964.f, MID_Y);

        if (t >= 12.56f && t < 13.08f)
            place(m_the, 958.f, MID_Y, 1.f - progress(t, 12.56f, 13.08f));

        // TIME IT'S HIT YOU, word by word
        if (t >= 13.08f && t < 14.4f)
            place(m_timeItsHitYou[t < 13.375f ? 0 : t < 13.625f ? 1 : t < 13.875f ? 2 : 3], 336.f, MID_Y);

        // YOUR LAST SURPRISE slowly fades in, then slowly fades out
        if (t >= 14.5f && t < 21.33f)
            place(m_lastSurprise, 1020.f, 514.f, progress(t, 14.5f, 16.4f) * (1.f - progress(t, 16.8f, 21.3f)));
    }

    void onAnimationEnd() override {
        m_didFinish = true;
        resetLevel();
    }

    ~NeverSeeItComing() {
        SoundManager::stop();
    }

    ANIMATION_CTOR_CREATE(NeverSeeItComing) {
        m_duration = 22.1f * SONG_STRETCH;

        // The player respawns when the animation ends, so the retry layer never needs to show up.
        m_retryLayerDelay = m_duration + 10.f;
    }

public:

    void start() override {
        Utils::setHighestZ(this);

        // Fit the 16:9 video area inside the screen and center it.
        m_k = std::min(m_size.width / VIDEO_W, m_size.height / VIDEO_H);
        m_offsetX = (m_size.width - VIDEO_W * m_k) / 2.f;
        m_offsetY = (m_size.height - VIDEO_H * m_k) / 2.f;

        addChild(CCLayerColor::create({255, 255, 251, 255}));

        // Calibrate the font size so this line is as wide as in the video (1260 px).
        CCLabelBMFont* reference = CCLabelBMFont::create("TIME IT'S HIT YOU", "merriweather.fnt"_spr);
        m_textScale = 1260.f * m_k / reference->getContentSize().width;

        float big = m_textScale * 1.17f;

        m_stack = {
            makeLabel("YOU'LL", big, true),
            makeLabel("NEVER", big, true),
            makeLabel("SEE", big, true),
            makeLabel("IT", big, true)
        };

        m_coming = makeLabel("COM" + repeat('I', 44) + "NNGG", m_textScale, true);
        m_youll = makeLabel("YOU'LL", m_textScale, false);
        m_see = makeLabel("SEE", m_textScale, false);

        m_thatMyMind = {
            makeLabel("THAT", m_textScale, true),
            makeLabel("THAT MY", m_textScale, true),
            makeLabel("THAT MY MIND", m_textScale, true)
        };

        m_is = makeLabel("IS", m_textScale, false);
        m_tooFast = makeLabel("TOO FAST", m_textScale, false);
        m_forEyes = makeLabel("FOR EYES", m_textScale, false);
        m_youreDone = makeLabel("YOU'RE DONE " + repeat('I', 42) + "NNN", m_textScale, true);
        m_by = makeLabel("BY", m_textScale, false);
        m_the = makeLabel("THE", m_textScale, false);

        m_timeItsHitYou = {
            makeLabel("TIME", m_textScale, true),
            makeLabel("TIME IT'S", m_textScale, true),
            makeLabel("TIME IT'S HIT", m_textScale, true),
            makeLabel("TIME IT'S HIT YOU", m_textScale, true)
        };

        m_lastSurprise = makeLabel("YOUR LAST SURPRISE", m_textScale * 0.92f, false);

        Utils::playSoundManual(Anim::NeverSeeItComing, "last-surprise.mp3", m_speed, 1.f);

        update(0.f);
        schedule(schedule_selector(NeverSeeItComing::update));
    }

};
