// Copyright 2023-2026 ShenMian
// License(Apache-2.0)

module;

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

export module sokoban;

import database;
import level;
import material;
import tile;

export class Sokoban {
  public:
    Sokoban() :
        level_(""),
        passed_sound_(passed_buffer_),
        material_("assets/img/default.png"),
        database_("database.db") {}

    void run(int argc, char* argv[]) {
        load_sounds();
        background_music_.play();

        database_.import_levels_from_file("assets/level/default.xsb");
        database_.import_levels_from_file("assets/level/box_world.xsb");

        // preview_levels(database_.import_levels_from_file("assets/level/default.xsb"));

        std::cout << R"(
           _____       __         __
          / ___/____  / /______  / /_  ____ _____
          \__ \/ __ \/ //_/ __ \/ __ \/ __ `/ __ \
         ___/ / /_/ / ,< / /_/ / /_/ / /_/ / / / /
        /____/\____/_/|_|\____/_.___/\__,_/_/ /_/

| Key                | Action                            |
| -------------------| --------------------------------- |
| W/A/S/D            | Move the character                |
| Up/Down/Left/Right | Move the character                |
| H/J/K/L            | Move the character                |
| Esc                | Reload current level              |
| BackSpace          | Single step undo                  |
| R                  | Rotate map clockwise              |
| -/=                | Switch to the previous/next level |
| P                  | Replay solution                   |
| Ctrl + I           | Switch instant move               |
| Ctrl + V           | Import level from clipboard       |

)";
        std::cout << R"(
                 1. Open the last session
                 2. Open level by id
                 3. Import from clipboard
                 4. Import from file

)";

        char option;
        std::cin >> option;

        switch (option) {
            case '1':
                break;

            case '2': {
                int id;
                std::cout << "Level ID: ";
                std::cin >> id;
                database_.upsert_level_session(id);
                break;
            }

            case '3': {
                level_ = import_level_from_clipboard().value();
                database_.upsert_level_session(level_);
                break;
            }

            case '4': {
                std::filesystem::path path;
                std::cout << "File path: ";
                std::cin >> path;
                const auto levels = database_.import_levels_from_file(path);
                database_.upsert_level_session(
                    database_.get_level_id(levels.front()).value()
                );
                break;
            }

            default:
                throw std::runtime_error("invalid option");
        }

        create_window();

        load_latest_session();

        input_thread_ = std::jthread([&](const std::stop_token& token) {
            while (!token.stop_requested()) {
                handle_input();
            }
        });

        while (window_.isOpen()) {
            handle_window_event();

            render();

            if (!level_.movements().empty()
                && std::isupper(level_.movements().back().back())
                && level_.passed()) {
                render();

                passed_sound_.play();
                std::this_thread::sleep_for(std::chrono::seconds(2));

                print_result();
                database_.update_level_solution(level_);
                database_.update_session_movement(
                    database_.get_level_id(level_).value(),
                    ""
                );

                load_next_unsolved_level();
            }
        }
        database_.update_session_movement(level_);
    }

  private:
    void render() {
        level_.render(window_, material_);
        window_.display();
        window_.clear(sf::Color(115, 115, 115));
    }

    void load_sounds() {
        if (!passed_buffer_.loadFromFile("assets/audio/success.wav")) {
            throw std::runtime_error("failed to load audio");
        }
        passed_sound_.setVolume(80.f);
        passed_sound_.setBuffer(passed_buffer_);

        if (!background_music_.openFromFile("assets/audio/background.wav")) {
            throw std::runtime_error("failed to load audio");
        }
        background_music_.setVolume(60.f);
        background_music_.setLooping(true);
    }

    std::optional<Level> import_level_from_clipboard() {
        const std::string clipboard = sf::Clipboard::getString().toAnsiString();
        if (!clipboard.empty()) {
            try {
                Level level(clipboard);
                database_.import_level(level);
                return level;
            } catch (...) {}
        }
        return std::nullopt;
    }

    // TODO
    void preview_levels(const std::vector<Level>& levels) {
        const sf::Vector2i cell_size = {
            5,
            static_cast<int>(std::ceil(levels.size() / 5.f))
        };
        const sf::Vector2i level_size = {500, 500};
        const sf::Vector2i spacing = {20, 20};

        sf::RenderTexture preview;
        if (!preview.resize(sf::Vector2u(
                cell_size.x * (level_size.x + spacing.x) - spacing.x,
                cell_size.y * (level_size.y + spacing.y) - spacing.y
            ))) {
            throw std::runtime_error("failed to resize render texture");
        }
        for (size_t i = 0; i < levels.size(); i++) {
            sf::RenderTexture target;
            if (!target.resize(sf::Vector2u(level_size.x, level_size.y))) {
                throw std::runtime_error("failed to resize render texture");
            }
            target.clear(sf::Color::Transparent);
            levels[i].render(target, material_);
            target.display();

            sf::Sprite sprite(target.getTexture());
            sprite.setPosition(
                {static_cast<float>(
                     (i % cell_size.x) * (level_size.x + spacing.x)
                 ),
                 static_cast<float>(
                     (i / cell_size.x) * (level_size.y + spacing.y)
                 )}
            );
            preview.draw(sprite);
        }
        preview.display();
        if (!preview.getTexture().copyToImage().saveToFile(
                "D:/Users/sms/Desktop/level.png"
            )) {
            throw std::runtime_error("failed to save image");
        }
    }

    void load_next_level() {
        const auto id = database_.get_level_id(level_).value();
        auto result = database_.get_level_by_id(id + 1);
        if (!result.has_value()) {
            return;
        }
        level_ = result.value();

        print_info();
        if (level_.metadata().contains("title")) {
            window_.setTitle("Sokoban - " + level_.metadata().at("title"));
        }

        database_.upsert_level_session(level_);
        level_.play(database_.get_level_session_movements(level_));
    }

    void load_prev_level() {
        const auto id = database_.get_level_id(level_).value();
        const auto result = database_.get_level_by_id(id - 1);
        if (!result.has_value())
            return;
        level_ = result.value();

        print_info();
        if (level_.metadata().contains("title")) {
            window_.setTitle("Sokoban - " + level_.metadata().at("title"));
        }

        database_.upsert_level_session(level_);
        level_.play(database_.get_level_session_movements(level_));
    }

    void load_next_unsolved_level() {
        auto id = database_.get_level_id(level_).value();
        while (true) {
            if (auto level = database_.get_level_by_id(++id); level.has_value()
                && !level.value().metadata().contains("answer")) {
                level_ = level.value();
                break;
            }
        }

        print_info();
        if (level_.metadata().contains("title")) {
            window_.setTitle("Sokoban - " + level_.metadata().at("title"));
        }

        database_.upsert_level_session(level_);
        level_.play(database_.get_level_session_movements(level_));
    }

    void load_latest_session() {
        level_ =
            database_
                .get_level_by_id(database_.get_latest_level_id().value_or(1))
                .value();

        print_info();
        if (level_.metadata().contains("title")) {
            window_.setTitle("Sokoban - " + level_.metadata().at("title"));
        }

        database_.upsert_level_session(level_);
        level_.play(database_.get_level_session_movements(level_));
    }

    void create_window() {
        const auto mode = sf::VideoMode::getDesktopMode();
        window_.create(
            sf::VideoMode({mode.size.x / 2, mode.size.y / 2}),
            "Sokoban"
        );
        sf::Image icon;
        if (!icon.loadFromFile("assets/img/crate.png")) {
            throw std::runtime_error("failed to load image");
        }
        window_.setIcon(icon.getSize(), icon.getPixelsPtr());
        window_.setFramerateLimit(60);
    }

    void handle_window_event() {
        while (const auto event = window_.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                input_thread_.request_stop();
                input_thread_.join();
                window_.close();
            } else if (const auto resized_event =
                           event->getIf<sf::Event::Resized>()) {
                window_.setView(sf::View(
                    sf::FloatRect({0.f, 0.f}, sf::Vector2f(resized_event->size))
                ));
            }
        }
    }

    void handle_input() {
        if (!window_.hasFocus())
            return;
        handle_mouse_input();
        handle_keyboard_input();
    }

    void handle_mouse_input() {
        if (!sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
            return;
        }

        const auto mouse_pos = level_.to_map_position(
            sf::Mouse::getPosition(window_),
            window_,
            material_
        );
        if (mouse_pos.x < 1 || mouse_pos.x > level_.size().x || mouse_pos.y < 1
            || mouse_pos.y > level_.size().y) {
            return;
        }

        if (mouse_select_clock_.getElapsedTime() < sf::seconds(0.25f)) {
            return;
        }
        mouse_select_clock_.restart();

        try {
            level_.at(mouse_pos);
        } catch (...) {
            return;
        }

        if (selected_crate_ != sf::Vector2i(-1, -1)) {
            if (level_.at(mouse_pos) & Tile::CrateMovable
                && selected_crate_ != mouse_pos) {
                sf::Clock clock;

                // 推动选中箱子到鼠标位置
                level_.clear(Tile::CrateMovable);

                std::vector<sf::Vector2i> path;
                for (auto pos = mouse_pos; came_from_.contains(pos);) {
                    path.push_back(pos);
                    pos = came_from_[pos];
                }
                std::reverse(path.begin(), path.end());

                auto crate_pos = selected_crate_;
                for (const auto& pos : path) {
                    sf::Vector2i push_dir;
                    push_dir.x = std::clamp(pos.x - crate_pos.x, -1, 1);
                    push_dir.y = std::clamp(pos.y - crate_pos.y, -1, 1);
                    const auto start = crate_pos - push_dir;
                    const auto end = pos - push_dir;
                    move_to(start, Tile::Wall | Tile::Crate);
                    move_to(end, Tile::Wall);
                    crate_pos = pos;
                }

                std::cout << "Move crate: "
                          << clock.getElapsedTime().asMicroseconds()
                          << "us\n"; // TODO: performance test
            } else if (level_.at(mouse_pos) & Tile::Crate
                       && selected_crate_ != mouse_pos) {
                // 切换选中的箱子
                level_.clear(Tile::CrateMovable);
                came_from_ = level_.calc_crate_movable(mouse_pos);
                selected_crate_ = mouse_pos;
            } else {
                // 取消选中箱子
                level_.clear(Tile::CrateMovable);
                selected_crate_ = {-1, -1};
            }
            return;
        } else if (level_.at(mouse_pos) & Tile::Crate) {
            // 选中鼠标处的箱子
            sf::Clock clock;
            came_from_ = level_.calc_crate_movable(mouse_pos);
            std::cout << "Calc crate movable: "
                      << clock.getElapsedTime().asMicroseconds()
                      << "us\n"; // TODO: performance test
            selected_crate_ = mouse_pos;
            return;
        }

        if (level_.at(mouse_pos) & Tile::Floor
            && !(level_.at(mouse_pos) & Tile::Crate)) {
            // 移动角色到点击位置
            move_to(mouse_pos, Tile::Wall | Tile::Crate);
        }
    }

    void move_to(const sf::Vector2i& pos, uint8_t border_tiles) {
        // 反着写是因为起始点可以为箱子, 但结束点不能
        auto path =
            level_.find_path(pos, level_.player_position(), border_tiles);
        auto current_pos = level_.player_position();
        std::string movement;
        while (!path.empty()) {
            const auto direction = path.back() - current_pos;
            path.pop_back();
            if (direction == sf::Vector2i(0, -1)) {
                movement += 'u';
            } else if (direction == sf::Vector2i(0, 1)) {
                movement += 'd';
            } else if (direction == sf::Vector2i(-1, 0)) {
                movement += 'l';
            } else if (direction == sf::Vector2i(1, 0)) {
                movement += 'r';
            }
            current_pos += direction;
        }
        level_.play(movement, move_interval_);
    }

    void handle_keyboard_input() {
        if (keyboard_input_clock_.getElapsedTime() < sf::seconds(0.25f)) {
            return;
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)
            || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)
            || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::K)) {
            level_.play("u");
            keyboard_input_clock_.restart();
        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)
                   || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)
                   || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::J)) {
            level_.play("d");
            keyboard_input_clock_.restart();
        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)
                   || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)
                   || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::H)) {
            level_.play("l");
            keyboard_input_clock_.restart();
        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)
                   || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)
                   || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::L)) {
            level_.play("r");
            keyboard_input_clock_.restart();
        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Backspace)) {
            level_.undo();
            selected_crate_ = {-1, -1};
            level_.clear(Tile::PlayerMovable | Tile::CrateMovable);
            keyboard_input_clock_.restart();
        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape)) {
            level_.reset();
            selected_crate_ = {-1, -1};
            level_.clear(Tile::PlayerMovable | Tile::CrateMovable);
            keyboard_input_clock_.restart();
        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::R)) {
            level_.rotate();
            keyboard_input_clock_.restart();
        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Hyphen)) {
            load_prev_level();
            keyboard_input_clock_.restart();
        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Equal)) {
            load_next_level();
            keyboard_input_clock_.restart();
        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::P)) {
            if (!level_.metadata().contains("solution"))
                return;
            if (!level_.movements().empty()) {
                level_.reset();
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
            level_.play(level_.metadata().at("solution"), move_interval_);
            keyboard_input_clock_.restart();
        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl)
                   && sf::Keyboard::isKeyPressed(sf::Keyboard::Key::V)) {
            level_ = import_level_from_clipboard().value();
            database_.upsert_level_session(level_);
            keyboard_input_clock_.restart();
        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl)
                   && sf::Keyboard::isKeyPressed(sf::Keyboard::Key::I)) {
            if (move_interval_ != std::chrono::milliseconds(0))
                move_interval_ = std::chrono::milliseconds(0);
            else
                move_interval_ = std::chrono::milliseconds(150);
            keyboard_input_clock_.restart();
        }
    }

    void print_info() {
        if (level_.metadata().contains("title"))
            std::cout << "Title: " << level_.metadata().at("title") << '\n';
        if (level_.metadata().contains("author"))
            std::cout << "Author: " << level_.metadata().at("author") << '\n';
    }

    void print_result() {
        const auto movement = level_.movement();
        std::cout << "Moves: " << movement.size() << '\n';
        std::cout << "Pushs: "
                  << std::count_if(
                         movement.begin(),
                         movement.end(),
                         [](auto c) { return std::isupper(c); }
                     )
                  << '\n';
        std::cout << "LURD : " << movement << '\n' << '\n';
    }

    Level level_;

    sf::RenderWindow window_;
    Material material_;

    sf::SoundBuffer passed_buffer_;
    sf::Sound passed_sound_;
    sf::Music background_music_;

    sf::Clock keyboard_input_clock_, mouse_select_clock_;
    std::jthread input_thread_;

    std::chrono::milliseconds move_interval_ = std::chrono::milliseconds(100);

    sf::Vector2i selected_crate_ = {-1, -1};
    std::unordered_map<sf::Vector2i, sf::Vector2i, Vector2Hash> came_from_;

    Database database_;
};
