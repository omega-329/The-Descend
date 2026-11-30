
#include "../Header/PlayState.h"
#include "../Header/Game.h"
#include "../Header/Pauzestate.h"
#include "../Header/InventoryState.h"
#include "../Header/ItemLoader.h"
#include "../Header/CombatState.h"
#include "../Header/EntityLoader.h"
#include "../Header/VictoryState.h"


PlayingState::PlayingState(Game& game, sf::Texture& texture)
    :  player(texture, 200.f), game(game)
{
    rng.seed(std::random_device{}());
    // Fresh run loadout: 4 weapons, 4 armor, and 3 distinct consumables
    // (one healing, one enemy-damage, one armor buff), all picked at random.
    auto items = loadStartingItems("../Data_folder/thebusiness.txt", rng);
    for (auto& item : items)
    {
        if (item)
            game.getCodex().markItemSeen(item->getName());
        player.getInventory().addItem(std::move(item));
    }

    if (!huntMusic.openFromFile("../sfx/Hunt OST.mp3"))
        std::cerr << "Could not load ../sfx/Hunt OST.mp3\n";
    else
    {
        huntMusic.setLooping(true);
        huntMusic.play();
    }

    if (!encounterSfx.openFromFile("../sfx/Enemy encounter.mp3"))
        std::cerr << "Could not load ../sfx/Enemy encounter.mp3\n";

    auto entities = loadEntities("../Data_folder/entities.txt");

    if (!genericEnemyTexture.loadFromFile("../Sprite/enemy.png"))
    {
        std::cerr << "ERROR: Could not load enemy.png!" << std::endl;
    }
    if (!genericHunterTexture.loadFromFile("../Sprite/hunter.png"))
    {
        std::cerr << "ERROR: Could not load hunter.png!" << std::endl;
    }
    // Load every entity's sprite once. Hunters get their own map for party
    // portraits; monsters get the battle lookup used when a fight starts.
    // Missing files (e.g. Xerxes for now) simply fall back at the use site.
    for (std::size_t i = 0; i < entities.size(); ++i)
    {
        const std::string& name = entities[i].getName();
        sf::Texture tex;
        if (tex.loadFromFile("../Sprite/" + name + ".png"))
        {
            if (i < kHunterCount)
                hunterTextures.emplace(name, std::move(tex));
            else
                battleTextures.emplace(name, std::move(tex));
        }
        else
        {
            std::cerr << "Warning: Missing sprite for " << name
                      << ", using fallback." << std::endl;
        }
    }
    std::vector<int> heroIndices;
    for (std::size_t i = 0; i < kHunterCount; ++i) heroIndices.push_back(static_cast<int>(i));
    std::shuffle(heroIndices.begin(), heroIndices.end(), rng);
    std::vector<int> enemyIndices;
    for (std::size_t i = kHunterCount; i < entities.size(); ++i) enemyIndices.push_back(static_cast<int>(i));
    std::shuffle(enemyIndices.begin(), enemyIndices.end(), rng);
    for (int i = 0; i < 4; ++i)
    {
        int index = heroIndices[i];
        const std::string& hunterName = entities[index].getName();
        auto hunterTex = hunterTextures.find(hunterName);
        const sf::Texture& portrait = (hunterTex != hunterTextures.end())
                            ? hunterTex->second
                            : genericHunterTexture;

        Character partyMember(
            hunterName,
            entities[index].getDescription(),
            entities[index].getLimbs(),
            portrait
        );
        partyMember.setTexture(portrait);   // center the sprite origin
        player.getParty().addMember(std::move(partyMember));

        // The hunter is now part of your run, so the codex knows them.
        game.getCodex().markSeen(entities[index].getName());
    }
    // Monsters must never appear on top of the player: at frame 1 that would
    // mean an instant, unavoidable fight. Re-roll any spawn closer than this.
    const sf::Vector2f playerCenter = player.getBounds().getCenter();
    constexpr float kSafeSpawnDistance = 260.f;

    for (int i = 0; i < 5; ++i)
    {
        int index = enemyIndices[i];
            Enemies monster(
                entities[index].getName(),
                entities[index].getDescription(),
                entities[index].getLimbs(),
                genericEnemyTexture
            );

        std::uniform_int_distribution xDist(500, 1099);
        std::uniform_int_distribution yDist(100, 699);

        sf::Vector2f spawnPos{1099.f, 100.f};      // far corner, used only if every roll fails

        for (int attempt = 0; attempt < 64; ++attempt)
        {
            const sf::Vector2f candidate{
                static_cast<float>(xDist(rng)),
                static_cast<float>(yDist(rng))
            };

            const float dx = candidate.x - playerCenter.x;
            const float dy = candidate.y - playerCenter.y;

            if (dx * dx + dy * dy >= kSafeSpawnDistance * kSafeSpawnDistance)
            {
                spawnPos = candidate;
                break;
            }
        }

        EnemyEntity monsterWorld(std::move(monster), genericEnemyTexture, spawnPos);

            enemiess.push_back(std::move(monsterWorld));
    }
}

void PlayingState::handleEvent(const sf::Event& event)
{
    if (event.is<sf::Event::KeyPressed>() &&
        event.getIf<sf::Event::KeyPressed>()->code == sf::Keyboard::Key::Escape)
    {
        game.pushState(std::make_unique<PauseMenuState>(game, game.getFont(), huntMusic));
    }
    if (event.is<sf::Event::KeyPressed>() &&
        event.getIf<sf::Event::KeyPressed>()->code == sf::Keyboard::Key::I)
    {
        game.pushState(std::make_unique<InventoryState>(game, player, game.getFont()));

    }
}

void PlayingState::update(float dt)
{
    // Freeze the map while the screen is fading. This also stops the empty-map
    // check below from restarting the victory fade every frame.
    if (game.isFading()) return;

    // Monsters are erased from the map as soon as their fight starts, so an
    // empty list means the last encounter has been resolved and won. This
    // update only runs when we are the top state, i.e. after CombatState popped.
    if (enemiess.empty())
    {
        std::vector<std::string> survivors;
        for (const auto& member : player.getParty().getMembers())
            if (member.isAlive())
                survivors.push_back(member.getName());

        // Same treatment as an encounter: 2s fade to black, swap into the
        // victory screen while black, then 2s fade back in.
        game.fadeThroughBlack(2.f, [this, survivors = std::move(survivors)]() {
            game.changeState(std::make_unique<VictoryState>(game, survivors));
        });
        return;
    }

    // Combat pushes this state down the stack, so update() stops running while
    // a fight is on. When combat pops, resume the map music from where it paused.
    if (huntMusic.getStatus() == sf::SoundSource::Status::Paused)
        huntMusic.play();

    player.handleInput(dt);
    player.update(dt);

    for (auto& e : enemiess) {
        e.update(dt);
    }
    for (auto it = enemiess.begin(); it != enemiess.end();)
    {
        if (player.getBounds().findIntersection(it->getBounds()))
        {
            Enemies encounter = it->getEnemy();
            std::string enemyName = it->getEnemy().getName();
            // Pointer stays valid: battleTextures / genericEnemyTexture live for
            // the whole PlayingState, which sits underneath CombatState.
            sf::Texture* textureToUse = (battleTextures.count(enemyName))
                              ? &battleTextures[enemyName]
                              : &genericEnemyTexture;
            game.getCodex().markSeen(enemyName);
            it = enemiess.erase(it);

            encounterSfx.play();
            huntMusic.pause();

            // 2s fade to black, swap into combat while the screen is black,
            // then 2s fade back in.
            game.fadeThroughBlack(2.f, [this, encounter = std::move(encounter), textureToUse]() {
                game.pushState(std::make_unique<CombatState>(game, player, encounter, *textureToUse));
            });
            return;
        }
        else {
            ++it;
        }
    }
}

void PlayingState::draw(sf::RenderWindow& window)
{
    player.draw(window);
    for (auto& e : enemiess)
        e.draw(window);
}