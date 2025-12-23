#ifndef SIGNAL_EMITTER_HPP
#define SIGNAL_EMITTER_HPP

#include <functional>
#include <unordered_map>
#include <vector>
#include <typeindex>
#include <any>
#include <iostream>

/**
 * @brief A type-safe signal emitter that allows different signal types (represented as structs).
 *
 * Each signal type is a distinct struct that defines the data associated with that event.
 * Listeners can register callbacks for a specific signal type, and when that signal is emitted,
 * all corresponding callbacks are invoked with the signal instance.
 *
 * This design avoids string-based dispatch and leverages compile-time type safety.
 *
 * Example:
 * @code
 * struct PlayerJoined { int player_id; std::string name; };
 * struct PlayerLeft   { int player_id; };
 *
 * SignalEmitter emitter;
 * emitter.connect<PlayerJoined>([](const PlayerJoined& e) {
 *     std::cout << e.name << " joined (id=" << e.player_id << ")\n";
 * });
 *
 * emitter.connect<PlayerLeft>([](const PlayerLeft& e) {
 *     std::cout << "Player " << e.player_id << " left\n";
 * });
 *
 * emitter.emit(PlayerJoined{42, "Joe"});
 * emitter.emit(PlayerLeft{42});
 * @endcode
 *
 * @note Suppose there is a signal type `T` and a listener is connected to it.
 * Since signals are emitted within a specific instance of `SignalEmitter`,
 * other `SignalEmitter` instances even if they use the same signal type `T`
 * will not trigger listeners connected to a different object.
 *
 * TODO: right now you can send many types through this emitter and you just connect to that type on the other side, if
 * we move the template to before the class then we can avoid the connect<T>(...) based usage, but then we need a
 * different emitter for each type. Not sure what is better, but leaving it as the former because its more flexible
 * right now
 */
class SignalEmitter {
  public:
    /**
     * @brief Connect a listener callback to a specific signal type.
     *
     * @tparam Signal The type of signal to listen for.
     * @param listener A function to call when a signal of type `Signal` is emitted. It must take
     *                 a `const Signal&` as its only parameter.
     *
     * @note Each listener is tied to the specific SignalEmitter instance.
     *       Signals emitted from another SignalEmitter instance will not trigger this listener,
     *       even if the signal type is the same.
     *
     * @example
     * @code
     * emitter.connect<PlayerJoined>([](const PlayerJoined& e) {
     *     std::cout << e.name << " joined (id=" << e.player_id << ")\n";
     * });
     * @endcode
     */
    template <typename Signal> void connect(std::function<void(const Signal &)> listener) {
        auto &vec = listeners[typeid(Signal)];
        vec.push_back(listener);
    }

    /**
     * @brief Emit a signal of a specific type, invoking all connected listeners for that type.
     *
     * @tparam Signal The type of the signal being emitted.
     * @param signal The signal instance to emit.
     *
     * @note Only listeners connected to this SignalEmitter instance will be invoked.
     *
     * @example
     * @code
     * emitter.emit(PlayerJoined{42, "Joe"});
     * @endcode
     */
    template <typename Signal> void emit(const Signal &signal) {
        auto it = listeners.find(typeid(Signal));
        if (it == listeners.end())
            return;

        for (auto &listener_any : it->second) {
            auto &fn = std::any_cast<std::function<void(const Signal &)> &>(listener_any);
            fn(signal);
        }
    }

  private:
    /**
     * @brief Stores all connected listeners, keyed by signal type.
     *
     * Uses `std::type_index` to differentiate signal types at runtime.
     * Each entry in the map is a vector of `std::any` objects holding
     * listener functions for that type.
     */
    std::unordered_map<std::type_index, std::vector<std::any>> listeners;
};

#endif // SIGNAL_EMITTER_HPP
