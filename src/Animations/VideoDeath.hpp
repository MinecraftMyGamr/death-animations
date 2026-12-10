#include "BaseAnimation.hpp"

// Plays a "video" made of numbered image frames (24 FPS) plus an audio file,
// both read from <save dir>/video-death. When the video ends, the player respawns.
class VideoDeath : public BaseAnimation {

private:

    static constexpr float FPS = 24.f;

    std::vector<asp::fs::Path> m_frames;
    asp::fs::Path m_audio;

    CCSprite* m_sprite = nullptr;
    CCTexture2D* m_currentTexture = nullptr;

    int m_currentFrame = -1;
    float m_elapsed = 0.f;

    static asp::fs::Path getFolder() {
        return Mod::get()->getSaveDir() / "video-death";
    }

    void showFrame(int index) {
        CCTexture2D* texture = CCTextureCache::sharedTextureCache()->addImage(m_frames[index].string().c_str(), false);

        if (!texture) return;

        if (!m_sprite) {
            m_sprite = CCSprite::createWithTexture(texture);
            m_sprite->setPosition(m_size / 2.f);

            CCSize frameSize = m_sprite->getContentSize();
            float scaleX = m_size.width / frameSize.width;
            float scaleY = m_size.height / frameSize.height;

            m_sprite->setScale(Utils::getSettingBool(Anim::VideoDeath, "fill-screen")
                ? std::max(scaleX, scaleY)
                : std::min(scaleX, scaleY));

            addChild(m_sprite);
        } else {
            m_sprite->setTexture(texture);
            CCSize textureSize = texture->getContentSize();
            m_sprite->setTextureRect(CCRect(0, 0, textureSize.width, textureSize.height));
        }

        // Free the previous frame so long videos don't fill up the memory.
        if (m_currentTexture && m_currentTexture != texture)
            CCTextureCache::sharedTextureCache()->removeTexture(m_currentTexture);

        m_currentTexture = texture;
        m_currentFrame = index;
    }

    void update(float dt) override {
        if (m_frames.empty()) return;

        m_elapsed += dt;

        int index = std::min(
            static_cast<int>(m_elapsed * FPS * m_speed),
            static_cast<int>(m_frames.size()) - 1
        );

        if (index != m_currentFrame)
            showFrame(index);
    }

    void onAnimationEnd() override {
        m_didFinish = true;
        resetLevel();
    }

    ~VideoDeath() {
        SoundManager::stop();

        if (m_currentTexture)
            CCTextureCache::sharedTextureCache()->removeTexture(m_currentTexture);
    }

    ANIMATION_CTOR_CREATE(VideoDeath) {
        (void)utils::file::createDirectoryAll(getFolder());

        m_frames = Utils::getAllFilesFromFolder(getFolder(), { ".png", ".jpg", ".jpeg" });

        std::sort(m_frames.begin(), m_frames.end(), [](const asp::fs::Path& a, const asp::fs::Path& b) {
            return a.string() < b.string();
        });

        std::vector<asp::fs::Path> sounds = Utils::getAllFilesFromFolder(getFolder(), { ".mp3", ".ogg", ".wav" });

        if (!sounds.empty())
            m_audio = sounds.front();

        m_duration = m_frames.empty() ? 2.f : m_frames.size() / FPS;

        // The player respawns when the video ends, so the retry layer never needs to show up.
        m_retryLayerDelay = m_duration + 10.f;
    }

public:

    void start() override {
        Utils::setHighestZ(this);

        addChild(CCLayerColor::create({0, 0, 0, 255}));

        if (m_frames.empty()) {
            CCLabelBMFont* lbl = CCLabelBMFont::create("No frames found.\nPut your PNG frames and audio\nin the Video Folder (see settings).", "bigFont.fnt");
            lbl->setAlignment(kCCTextAlignmentCenter);
            lbl->setScale(0.45f);
            lbl->setPosition(m_size / 2.f);
            addChild(lbl);
            return;
        }

        if (!m_audio.empty())
            Utils::playSoundManual(Anim::VideoDeath, m_speed, 1.f, m_audio);

        showFrame(0);

        schedule(schedule_selector(VideoDeath::update));
    }

};
