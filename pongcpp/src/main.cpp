// ============================================================
//  GhostPong — Two-player Ping Pong  (SFML 2.6)
//  Controls:
//    Player 1 (left):  W / S
//    Player 2 (right): UP / DOWN arrow
//    P  — pause / resume
//    R  — restart after game over
//    ESC — quit
// ============================================================

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include <cmath>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <random>

// ── Constants ─────────────────────────────────────────────
constexpr unsigned WIN_W       = 1000;
constexpr unsigned WIN_H       = 600;
constexpr float    PADDLE_W    = 14.f;
constexpr float    PADDLE_H    = 90.f;
constexpr float    PADDLE_SPEE = 460.f;   // px / sec
constexpr float    BALL_SIZE   = 12.f;
constexpr float    BALL_SPEED_INIT = 380.f;
constexpr float    BALL_SPEED_MAX  = 820.f;
constexpr float    BALL_ACCEL      = 28.f; // speed added per bounce
constexpr float    PADDLE_MARGIN   = 28.f;
constexpr int      WIN_SCORE   = 7;
constexpr float    COURT_LINE_W    = 2.f;
constexpr float    FLASH_DURATION  = 0.12f;

// Colours (palette: deep navy + neon teal accents)
const sf::Color COL_BG        { 8,  10,  22, 255 };
const sf::Color COL_NET       { 30,  34,  68, 255 };
const sf::Color COL_P1        { 99, 102, 241, 255 };  // indigo
const sf::Color COL_P2        { 236, 72, 153, 255 };  // pink
const sf::Color COL_BALL      { 240, 245, 255, 255 };
const sf::Color COL_TEXT      { 200, 205, 240, 255 };
const sf::Color COL_DIM       { 60,  65, 100, 255 };
const sf::Color COL_FLASH_P1  { 120, 130, 255,  80 };
const sf::Color COL_FLASH_P2  { 255, 100, 180,  80 };

// ── Utility ───────────────────────────────────────────────
static float lerp(float a, float b, float t) { return a + (b - a) * t; }

static sf::Color lerpColor(sf::Color a, sf::Color b, float t) {
    return {
        (uint8_t)lerp(a.r, b.r, t),
        (uint8_t)lerp(a.g, b.g, t),
        (uint8_t)lerp(a.b, b.b, t),
        (uint8_t)lerp(a.a, b.a, t),
    };
}

// Procedural beep via SoundBuffer (triangle wave, no file needed)
static sf::SoundBuffer makeTone(float freq, float durSec, float vol = 0.35f) {
    const unsigned sampleRate = 44100;
    unsigned count = (unsigned)(sampleRate * durSec);
    std::vector<sf::Int16> samples(count);
    for (unsigned i = 0; i < count; ++i) {
        float t    = (float)i / sampleRate;
        float env  = std::min(1.f, std::min(t / 0.005f, (durSec - t) / 0.005f));
        float wave = 2.f * std::fmod(t * freq, 1.f) - 1.f;  // sawtooth → soft via envelope
        samples[i] = (sf::Int16)(wave * env * vol * 32767.f);
    }
    sf::SoundBuffer buf;
    buf.loadFromSamples(samples.data(), count, 1, sampleRate);
    return buf;
}

// ── Particle ──────────────────────────────────────────────
struct Particle {
    sf::Vector2f pos, vel;
    float        life, maxLife;
    sf::Color    color;
    float        size;
};

// ── Game State ────────────────────────────────────────────
enum class State { Intro, Playing, Paused, PointFlash, GameOver };

struct Paddle {
    sf::RectangleShape shape;
    float              score = 0;
    float              vy    = 0;        // for trail smoothing
};

struct Ball {
    sf::CircleShape shape;
    sf::Vector2f    vel;
    float           speed = BALL_SPEED_INIT;
    std::vector<sf::Vector2f> trail;
};

// ── Main ──────────────────────────────────────────────────
int main() {
    std::srand((unsigned)std::time(nullptr));
    std::mt19937 rng((unsigned)std::time(nullptr));

    // ── Window ──────────────────────────────────────────
    sf::RenderWindow window(
        sf::VideoMode(WIN_W, WIN_H),
        "GhostPong",
        sf::Style::Close | sf::Style::Titlebar
    );
    window.setFramerateLimit(240);
    window.setVerticalSyncEnabled(true);

    // ── Font (built-in fallback) ─────────────────────────
    sf::Font font;
    bool fontLoaded = false;
    // Try common system font paths
    const char* fontPaths[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSansBold.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
        nullptr
    };
    for (int i = 0; fontPaths[i] != nullptr; ++i) {
        if (font.loadFromFile(fontPaths[i])) { fontLoaded = true; break; }
    }

    // ── Sounds ──────────────────────────────────────────
    sf::SoundBuffer bufPaddleHit = makeTone(480.f, 0.06f, 0.4f);
    sf::SoundBuffer bufWallHit   = makeTone(300.f, 0.05f, 0.25f);
    sf::SoundBuffer bufScore     = makeTone(660.f, 0.18f, 0.5f);
    sf::SoundBuffer bufWin       = makeTone(880.f, 0.4f,  0.5f);
    sf::Sound       sound;

    auto playBuf = [&](const sf::SoundBuffer& buf) {
        sound.setBuffer(buf);
        sound.play();
    };

    // ── Helper: create text ──────────────────────────────
    auto makeText = [&](const std::string& str, unsigned sz, sf::Color col) {
        sf::Text t;
        if (fontLoaded) t.setFont(font);
        t.setString(str);
        t.setCharacterSize(sz);
        t.setFillColor(col);
        t.setStyle(sf::Text::Bold);
        return t;
    };
    auto centerX = [&](sf::Text& t, float y) {
        sf::FloatRect r = t.getLocalBounds();
        t.setOrigin(r.left + r.width / 2.f, r.top + r.height / 2.f);
        t.setPosition(WIN_W / 2.f, y);
    };

    // ── Paddle setup ────────────────────────────────────
    auto makePaddle = [&](float x, sf::Color col) {
        Paddle p;
        p.shape.setSize({ PADDLE_W, PADDLE_H });
        p.shape.setFillColor(col);
        p.shape.setOrigin(PADDLE_W / 2.f, PADDLE_H / 2.f);
        p.shape.setPosition(x, WIN_H / 2.f);
        return p;
    };
    Paddle p1 = makePaddle(PADDLE_MARGIN + PADDLE_W / 2.f, COL_P1);
    Paddle p2 = makePaddle(WIN_W - PADDLE_MARGIN - PADDLE_W / 2.f, COL_P2);

    // ── Ball setup ──────────────────────────────────────
    Ball ball;
    ball.shape.setRadius(BALL_SIZE / 2.f);
    ball.shape.setOrigin(BALL_SIZE / 2.f, BALL_SIZE / 2.f);
    ball.shape.setFillColor(COL_BALL);
    ball.trail.reserve(12);

    auto resetBall = [&](int towardPlayer) {
        ball.shape.setPosition(WIN_W / 2.f, WIN_H / 2.f);
        ball.speed = BALL_SPEED_INIT;
        ball.trail.clear();
        std::uniform_real_distribution<float> angDist(-0.45f, 0.45f);
        float angle = angDist(rng);
        float dx    = std::cos(angle) * (towardPlayer == 1 ? -1.f : 1.f);
        float dy    = std::sin(angle);
        ball.vel    = { dx * ball.speed, dy * ball.speed };
    };

    // ── Particles ───────────────────────────────────────
    std::vector<Particle> particles;

    auto spawnParticles = [&](sf::Vector2f pos, sf::Color col, int count) {
        std::uniform_real_distribution<float> angleDist(0.f, 6.2832f);
        std::uniform_real_distribution<float> speedDist(60.f, 280.f);
        std::uniform_real_distribution<float> sizeDist(2.f, 6.f);
        std::uniform_real_distribution<float> lifeDist(0.3f, 0.7f);
        for (int i = 0; i < count; ++i) {
            float a = angleDist(rng), s = speedDist(rng), life = lifeDist(rng);
            particles.push_back({ pos, { std::cos(a)*s, std::sin(a)*s }, life, life, col, sizeDist(rng) });
        }
    };

    // ── Game state ──────────────────────────────────────
    State   state     = State::Intro;
    int     flashWho  = 0;     // 1 or 2
    float   flashTime = 0.f;
    float   flashAlpha= 0.f;
    int     winner    = 0;
    float   introPulse= 0.f;

    // Countdown before serve
    float   countdownTimer = 0.f;
    bool    counting       = false;
    int     countdownNum   = 3;

    // Score glows
    float   scoreGlow1 = 0.f, scoreGlow2 = 0.f;

    auto startCountdown = [&](int toward) {
        counting      = true;
        countdownNum  = 3;
        countdownTimer= 1.0f;
        resetBall(toward);  // position only; ball won't move during count
        ball.vel = {0.f, 0.f};
    };

    auto fullReset = [&]() {
        p1.score = 0; p2.score = 0;
        p1.shape.setPosition(PADDLE_MARGIN + PADDLE_W / 2.f, WIN_H / 2.f);
        p2.shape.setPosition(WIN_W - PADDLE_MARGIN - PADDLE_W / 2.f, WIN_H / 2.f);
        particles.clear();
        winner = 0;
        startCountdown(1);
        state = State::Playing;
    };

    // ── Shapes for field ─────────────────────────────────
    // Net (dashed) — drawn as many short rects
    std::vector<sf::RectangleShape> netDashes;
    {
        float dashH = 14.f, gapH = 10.f, x = WIN_W / 2.f - COURT_LINE_W / 2.f;
        for (float y = 0.f; y < WIN_H; y += dashH + gapH) {
            sf::RectangleShape d({ COURT_LINE_W, dashH });
            d.setPosition(x, y);
            d.setFillColor(COL_NET);
            netDashes.push_back(d);
        }
    }

    // Top & bottom walls
    sf::RectangleShape wallTop({ (float)WIN_W, 3.f });
    wallTop.setFillColor(COL_NET);
    sf::RectangleShape wallBot({ (float)WIN_W, 3.f });
    wallBot.setPosition(0.f, WIN_H - 3.f);
    wallBot.setFillColor(COL_NET);

    // Glow rectangle for scoring flash
    sf::RectangleShape flashRect({ (float)WIN_W, (float)WIN_H });
    flashRect.setPosition(0, 0);

    // ── Score circle backdrops ────────────────────────────
    sf::CircleShape scoreBg1(38.f), scoreBg2(38.f);
    scoreBg1.setOrigin(38.f, 38.f);
    scoreBg2.setOrigin(38.f, 38.f);
    scoreBg1.setPosition(WIN_W / 2.f - 80.f, 46.f);
    scoreBg2.setPosition(WIN_W / 2.f + 80.f, 46.f);
    scoreBg1.setFillColor({ 20, 22, 45, 200 });
    scoreBg2.setFillColor({ 20, 22, 45, 200 });
    scoreBg1.setOutlineThickness(2.f);
    scoreBg2.setOutlineThickness(2.f);
    scoreBg1.setOutlineColor(COL_P1);
    scoreBg2.setOutlineColor(COL_P2);

    // ── Clock ────────────────────────────────────────────
    sf::Clock clock;

    // ────────────────────────────────────────────────────
    //  GAME LOOP
    // ────────────────────────────────────────────────────
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        dt = std::min(dt, 0.05f);  // clamp for resizes / pauses
        introPulse += dt * 2.5f;

        // ── Events ──────────────────────────────────────
        sf::Event ev;
        while (window.pollEvent(ev)) {
            if (ev.type == sf::Event::Closed)
                window.close();

            if (ev.type == sf::Event::KeyPressed) {
                switch (ev.key.code) {
                    case sf::Keyboard::Escape:
                        window.close();
                        break;

                    case sf::Keyboard::P:
                        if (state == State::Playing)  state = State::Paused;
                        else if (state == State::Paused) state = State::Playing;
                        break;

                    case sf::Keyboard::R:
                        if (state == State::GameOver) fullReset();
                        break;

                    case sf::Keyboard::Return:
                    case sf::Keyboard::Space:
                        if (state == State::Intro) fullReset();
                        break;

                    default: break;
                }
            }
        }

        // ── Update ──────────────────────────────────────
        if (state == State::Playing) {

            // Countdown
            if (counting) {
                countdownTimer -= dt;
                if (countdownTimer <= 0.f) {
                    --countdownNum;
                    if (countdownNum < 0) {
                        counting = false;
                        // Actually serve
                        std::uniform_real_distribution<float> angDist(-0.45f, 0.45f);
                        float angle = angDist(rng);
                        float dir   = (std::rand() % 2 == 0) ? 1.f : -1.f;
                        float dx = std::cos(angle) * dir;
                        float dy = std::sin(angle);
                        ball.vel = { dx * ball.speed, dy * ball.speed };
                    } else {
                        countdownTimer = 0.85f;
                    }
                }
            }

            // Paddle 1 (W / S)
            {
                float moveDir = 0.f;
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) moveDir -= 1.f;
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) moveDir += 1.f;
                float newY = p1.shape.getPosition().y + moveDir * PADDLE_SPEE * dt;
                newY = std::clamp(newY, PADDLE_H / 2.f + 3.f, WIN_H - PADDLE_H / 2.f - 3.f);
                p1.vy = (newY - p1.shape.getPosition().y) / dt;
                p1.shape.setPosition(p1.shape.getPosition().x, newY);
            }

            // Paddle 2 (UP / DOWN)
            {
                float moveDir = 0.f;
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up))   moveDir -= 1.f;
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))  moveDir += 1.f;
                float newY = p2.shape.getPosition().y + moveDir * PADDLE_SPEE * dt;
                newY = std::clamp(newY, PADDLE_H / 2.f + 3.f, WIN_H - PADDLE_H / 2.f - 3.f);
                p2.vy = (newY - p2.shape.getPosition().y) / dt;
                p2.shape.setPosition(p2.shape.getPosition().x, newY);
            }

            if (!counting) {
                // Ball trail
                ball.trail.insert(ball.trail.begin(), ball.shape.getPosition());
                if ((int)ball.trail.size() > 10) ball.trail.pop_back();

                // Move ball
                ball.shape.move(ball.vel * dt);
                auto bp = ball.shape.getPosition();

                // Wall bounce (top/bot)
                if (bp.y - BALL_SIZE / 2.f <= 3.f) {
                    ball.vel.y = std::abs(ball.vel.y);
                    ball.shape.setPosition(bp.x, 3.f + BALL_SIZE / 2.f);
                    spawnParticles(bp, { 180, 190, 255, 255 }, 5);
                    playBuf(bufWallHit);
                }
                if (bp.y + BALL_SIZE / 2.f >= WIN_H - 3.f) {
                    ball.vel.y = -std::abs(ball.vel.y);
                    ball.shape.setPosition(bp.x, WIN_H - 3.f - BALL_SIZE / 2.f);
                    spawnParticles(bp, { 180, 190, 255, 255 }, 5);
                    playBuf(bufWallHit);
                }
                bp = ball.shape.getPosition();

                // Helper: AABB ball vs paddle collision
                auto checkPaddle = [&](Paddle& pad, float signX) -> bool {
                    sf::FloatRect pb = pad.shape.getGlobalBounds();
                    sf::FloatRect bb = ball.shape.getGlobalBounds();
                    if (pb.intersects(bb)) {
                        // Reflect X
                        ball.vel.x = signX * std::abs(ball.vel.x);
                        // Add spin from paddle movement
                        float rel = (ball.shape.getPosition().y - pad.shape.getPosition().y) / (PADDLE_H / 2.f);
                        ball.vel.y = rel * ball.speed * 0.85f + pad.vy * 0.12f;

                        // Clamp angle — not too flat, not too steep
                        float maxAngle = 0.92f;
                        float len = std::hypot(ball.vel.x, ball.vel.y);
                        if (len > 0.f) {
                            float angle = std::atan2(ball.vel.y, ball.vel.x);
                            float clamp = std::clamp(std::abs(angle), 0.18f, maxAngle);
                            ball.vel.y = std::sin(clamp * (ball.vel.y < 0 ? -1.f : 1.f)) * len;
                            ball.vel.x = std::cos(clamp) * (ball.vel.x < 0 ? -1.f : 1.f) * len;
                        }

                        // Speed up
                        ball.speed = std::min(ball.speed + BALL_ACCEL, BALL_SPEED_MAX);
                        float norm = std::hypot(ball.vel.x, ball.vel.y);
                        if (norm > 0.f) ball.vel = ball.vel / norm * ball.speed;

                        // Push ball out of paddle
                        if (signX > 0) ball.shape.setPosition(pb.left + pb.width + BALL_SIZE / 2.f + 1.f, bp.y);
                        else           ball.shape.setPosition(pb.left - BALL_SIZE / 2.f - 1.f, bp.y);

                        spawnParticles(ball.shape.getPosition(),
                            signX > 0 ? COL_P1 : COL_P2, 12);
                        playBuf(bufPaddleHit);
                        return true;
                    }
                    return false;
                };

                checkPaddle(p1, 1.f);
                checkPaddle(p2, -1.f);
                bp = ball.shape.getPosition();

                // Scoring
                if (bp.x < -BALL_SIZE) {
                    ++p2.score; scoreGlow2 = 1.f;
                    spawnParticles({ 0.f, (float)(std::rand() % WIN_H) }, COL_P2, 30);
                    playBuf(bufScore);
                    if (p2.score >= WIN_SCORE) { state = State::GameOver; winner = 2; playBuf(bufWin); }
                    else { flashWho = 2; flashTime = FLASH_DURATION; state = State::PointFlash; startCountdown(1); }
                } else if (bp.x > WIN_W + BALL_SIZE) {
                    ++p1.score; scoreGlow1 = 1.f;
                    spawnParticles({ (float)WIN_W, (float)(std::rand() % WIN_H) }, COL_P1, 30);
                    playBuf(bufScore);
                    if (p1.score >= WIN_SCORE) { state = State::GameOver; winner = 1; playBuf(bufWin); }
                    else { flashWho = 1; flashTime = FLASH_DURATION; state = State::PointFlash; startCountdown(2); }
                }
            } // !counting

            // Glow decay
            scoreGlow1 = std::max(0.f, scoreGlow1 - dt * 2.5f);
            scoreGlow2 = std::max(0.f, scoreGlow2 - dt * 2.5f);
        }

        // Point flash
        if (state == State::PointFlash) {
            flashTime -= dt;
            flashAlpha = (flashTime / FLASH_DURATION) * 100.f;
            if (flashTime <= 0.f) { state = State::Playing; }
        }

        // Particles
        for (auto& p : particles) {
            p.pos  += p.vel * dt;
            p.vel  *= (1.f - dt * 3.5f);
            p.life -= dt;
        }
        particles.erase(std::remove_if(particles.begin(), particles.end(),
            [](const Particle& p) { return p.life <= 0.f; }), particles.end());

        // ── Draw ────────────────────────────────────────
        window.clear(COL_BG);

        // Net & walls
        for (auto& d : netDashes) window.draw(d);
        window.draw(wallTop);
        window.draw(wallBot);

        // Score backdrop glow
        if (scoreGlow1 > 0.f) {
            scoreBg1.setOutlineColor(lerpColor(COL_P1, { 255, 255, 255, 255 }, scoreGlow1 * 0.5f));
            scoreBg1.setOutlineThickness(2.f + scoreGlow1 * 4.f);
        } else { scoreBg1.setOutlineThickness(2.f); scoreBg1.setOutlineColor(COL_P1); }
        if (scoreGlow2 > 0.f) {
            scoreBg2.setOutlineColor(lerpColor(COL_P2, { 255, 255, 255, 255 }, scoreGlow2 * 0.5f));
            scoreBg2.setOutlineThickness(2.f + scoreGlow2 * 4.f);
        } else { scoreBg2.setOutlineThickness(2.f); scoreBg2.setOutlineColor(COL_P2); }
        window.draw(scoreBg1);
        window.draw(scoreBg2);

        // Scores
        auto s1 = makeText(std::to_string((int)p1.score), 36, COL_P1);
        auto s2 = makeText(std::to_string((int)p2.score), 36, COL_P2);
        { sf::FloatRect r = s1.getLocalBounds(); s1.setOrigin(r.left+r.width/2.f, r.top+r.height/2.f); s1.setPosition(WIN_W/2.f - 80.f, 46.f); }
        { sf::FloatRect r = s2.getLocalBounds(); s2.setOrigin(r.left+r.width/2.f, r.top+r.height/2.f); s2.setPosition(WIN_W/2.f + 80.f, 46.f); }
        window.draw(s1);
        window.draw(s2);

        // Player labels
        auto lbl1 = makeText("P1", 11, COL_P1);
        auto lbl2 = makeText("P2", 11, COL_P2);
        lbl1.setStyle(sf::Text::Regular);
        lbl2.setStyle(sf::Text::Regular);
        lbl1.setPosition(WIN_W/2.f - 118.f, 70.f);
        lbl2.setPosition(WIN_W/2.f +  96.f, 70.f);
        window.draw(lbl1);
        window.draw(lbl2);

        // Particles
        for (auto& p : particles) {
            float t = p.life / p.maxLife;
            sf::CircleShape c(p.size * t);
            c.setOrigin(p.size * t, p.size * t);
            c.setPosition(p.pos);
            sf::Color col = p.color;
            col.a = (uint8_t)(t * 220.f);
            c.setFillColor(col);
            window.draw(c);
        }

        if (state == State::Intro) {
            // Draw faded paddles and ball for preview feel
            window.draw(p1.shape);
            window.draw(p2.shape);

            // Title
            auto title = makeText("GHOSTPONG", 64, COL_BALL);
            centerX(title, WIN_H / 2.f - 70.f);
            window.draw(title);

            // Subtitle
            auto sub = makeText("Two Player  ·  First to " + std::to_string(WIN_SCORE) + " wins", 18, COL_DIM);
            centerX(sub, WIN_H / 2.f - 10.f);
            window.draw(sub);

            // Controls
            auto c1 = makeText("P1:  W / S                     P2:  \u2191 / \u2193", 15, COL_DIM);
            centerX(c1, WIN_H / 2.f + 38.f);
            c1.setStyle(sf::Text::Regular);
            window.draw(c1);

            // Press Enter
            float pulse = (std::sin(introPulse) + 1.f) / 2.f;
            auto pressEnter = makeText("Press SPACE or ENTER to start", 17,
                lerpColor({ 60, 65, 100, 255 }, { 200, 210, 255, 255 }, pulse));
            centerX(pressEnter, WIN_H / 2.f + 90.f);
            window.draw(pressEnter);

            // Controls footer
            auto footer = makeText("P  Pause     R  Restart     ESC  Quit", 12, COL_DIM);
            footer.setStyle(sf::Text::Regular);
            centerX(footer, WIN_H - 24.f);
            window.draw(footer);

        } else {
            // Ball trail
            for (int i = (int)ball.trail.size() - 1; i >= 0; --i) {
                float t = 1.f - (float)i / (float)ball.trail.size();
                float r = (BALL_SIZE / 2.f) * t * 0.85f;
                sf::CircleShape tc(r);
                tc.setOrigin(r, r);
                tc.setPosition(ball.trail[i]);
                sf::Color tc_col = COL_BALL;
                tc_col.a = (uint8_t)(t * 80.f);
                tc.setFillColor(tc_col);
                window.draw(tc);
            }

            // Paddles (with rounded look via outline)
            p1.shape.setOutlineThickness(2.f);
            p1.shape.setOutlineColor({ 140, 145, 255, 100 });
            p2.shape.setOutlineThickness(2.f);
            p2.shape.setOutlineColor({ 255, 110, 185, 100 });
            window.draw(p1.shape);
            window.draw(p2.shape);

            // Ball
            if (state != State::PointFlash) {
                window.draw(ball.shape);
            }

            // Countdown overlay
            if (counting && countdownNum >= 0) {
                std::string nums[] = { "GO!", "1", "2", "3" };
                sf::Color  cols[]  = { { 140, 230, 140, 220 }, COL_BALL, COL_BALL, COL_BALL };
                auto cnt = makeText(nums[countdownNum], 80, cols[countdownNum]);
                float alpha = std::min(1.f, (countdownTimer / 0.85f) * 1.5f);
                sf::Color cc = cnt.getFillColor();
                cc.a = (uint8_t)(alpha * 200.f);
                cnt.setFillColor(cc);
                centerX(cnt, WIN_H / 2.f - 20.f);
                window.draw(cnt);
            }

            // Flash overlay
            if (state == State::PointFlash) {
                sf::Color fc = (flashWho == 1) ? COL_FLASH_P1 : COL_FLASH_P2;
                fc.a = (uint8_t)flashAlpha;
                flashRect.setFillColor(fc);
                window.draw(flashRect);
            }

            // Pause overlay
            if (state == State::Paused) {
                sf::RectangleShape overlay({ (float)WIN_W, (float)WIN_H });
                overlay.setFillColor({ 0, 0, 0, 140 });
                window.draw(overlay);
                auto pt = makeText("PAUSED", 60, COL_BALL);
                centerX(pt, WIN_H / 2.f - 30.f);
                window.draw(pt);
                auto pr = makeText("Press P to resume", 18, COL_DIM);
                pr.setStyle(sf::Text::Regular);
                centerX(pr, WIN_H / 2.f + 30.f);
                window.draw(pr);
            }

            // Game Over overlay
            if (state == State::GameOver) {
                sf::RectangleShape overlay({ (float)WIN_W, (float)WIN_H });
                overlay.setFillColor({ 0, 0, 0, 160 });
                window.draw(overlay);

                sf::Color wcol = (winner == 1) ? COL_P1 : COL_P2;
                std::string winStr = "PLAYER " + std::to_string(winner) + "  WINS!";
                auto wt = makeText(winStr, 54, wcol);
                centerX(wt, WIN_H / 2.f - 50.f);
                window.draw(wt);

                auto scoreStr = std::to_string((int)p1.score) + "  —  " + std::to_string((int)p2.score);
                auto sc = makeText(scoreStr, 28, COL_TEXT);
                centerX(sc, WIN_H / 2.f + 18.f);
                window.draw(sc);

                float pulse = (std::sin(introPulse) + 1.f) / 2.f;
                auto rr = makeText("Press R to play again", 17,
                    lerpColor(COL_DIM, COL_TEXT, pulse));
                centerX(rr, WIN_H / 2.f + 72.f);
                window.draw(rr);
            }

            // Footer HUD (always visible during play)
            if (state == State::Playing || state == State::Paused) {
                auto footer = makeText("P  Pause     R  Restart     ESC  Quit", 11, COL_DIM);
                footer.setStyle(sf::Text::Regular);
                centerX(footer, WIN_H - 18.f);
                window.draw(footer);

                // Win condition reminder
                auto wc = makeText("First to " + std::to_string(WIN_SCORE), 11, COL_DIM);
                wc.setStyle(sf::Text::Regular);
                centerX(wc, 12.f);
                window.draw(wc);
            }
        }

        window.display();
    }

    return 0;
}
