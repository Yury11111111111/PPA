#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

// Та же предметная область и те же события, но реакции на события
// вынесены в независимые классы-наблюдатели.

enum class OrderStatus {
    Created,
    Paid,
    Packed,
    Shipped,
    Cancelled
};

std::string statusToString(OrderStatus status) {
    switch (status) {
    case OrderStatus::Created:   return "CREATED";
    case OrderStatus::Paid:      return "PAID";
    case OrderStatus::Packed:    return "PACKED";
    case OrderStatus::Shipped:   return "SHIPPED";
    case OrderStatus::Cancelled: return "CANCELLED";
    }
    return "UNKNOWN";
}

struct Order {
    int id{};
    std::string customer;
    double amount{};
    OrderStatus status{OrderStatus::Created};
};

struct OrderEvent {
    Order order;
    OrderStatus previousStatus;
    OrderStatus currentStatus;
};

// Observer: все подписчики реализуют единый контракт.
class IOrderObserver {
public:
    virtual ~IOrderObserver() = default;
    virtual void onOrderChanged(const OrderEvent& event) = 0;
};

// Subject / Publisher: не знает конкретных подписчиков и их назначение.
class OrderEventBus {
    std::vector<std::shared_ptr<IOrderObserver>> observers_;

public:
    void attach(const std::shared_ptr<IOrderObserver>& observer) {
        const auto alreadyAttached = std::find_if(
            observers_.begin(), observers_.end(),
            [&](const auto& current) { return current.get() == observer.get(); });

        if (alreadyAttached == observers_.end()) {
            observers_.push_back(observer);
        }
    }

    void detach(const std::shared_ptr<IOrderObserver>& observer) {
        observers_.erase(
            std::remove_if(observers_.begin(), observers_.end(),
                [&](const auto& current) { return current.get() == observer.get(); }),
            observers_.end());
    }

    void notify(const OrderEvent& event) const {
        // Копия списка позволяет безопасно менять подписки во время уведомления.
        // shared_ptr также сохраняет жизнь текущих подписчиков до конца рассылки.
        const auto subscribers = observers_;

        for (const auto& observer : subscribers) {
            try {
                observer->onOrderChanged(event);
            }
            catch (const std::exception& e) {
                // Ошибка одного подписчика не прерывает уведомление остальных.
                std::cerr << "[observer failed] " << e.what() << '\n';
            }
            catch (...) {
                std::cerr << "[observer failed] unknown exception\n";
            }
        }
    }
};

class InventoryService {
public:
    void reserve(const Order& order) {
        std::cout << "[inventory] Reserved goods for order #" << order.id << '\n';
    }
    void release(const Order& order) {
        std::cout << "[inventory] Released goods for order #" << order.id << '\n';
    }
};

class PaymentService {
public:
    void charge(const Order& order) {
        std::cout << "[payment] Charged $" << order.amount << " for order #" << order.id << '\n';
    }
    void refund(const Order& order) {
        std::cout << "[payment] Refunded order #" << order.id << '\n';
    }
};

// Каждый наблюдатель отвечает только за одну реакцию.
class EmailObserver : public IOrderObserver {
public:
    void onOrderChanged(const OrderEvent& event) override {
        switch (event.currentStatus) {
        case OrderStatus::Created:   std::cout << "[email] Order created for " << event.order.customer << '\n'; break;
        case OrderStatus::Paid:      std::cout << "[email] Payment received\n"; break;
        case OrderStatus::Packed:    std::cout << "[email] Your order is packed\n"; break;
        case OrderStatus::Shipped:   std::cout << "[email] Your order has been shipped\n"; break;
        case OrderStatus::Cancelled: std::cout << "[email] Your order was cancelled\n"; break;
        }
    }
};

class SmsObserver : public IOrderObserver {
public:
    void onOrderChanged(const OrderEvent& event) override {
        if (event.currentStatus == OrderStatus::Paid ||
            event.currentStatus == OrderStatus::Shipped ||
            event.currentStatus == OrderStatus::Cancelled) {
            // Имитация отказа внешнего SMS-шлюза для второго клиента.
            if (event.order.customer == "bob@example.com" &&
                event.currentStatus == OrderStatus::Paid) {
                throw std::runtime_error("SMS gateway is unavailable");
            }
            std::cout << "[sms] Status notification to " << event.order.customer
                      << ": " << statusToString(event.currentStatus) << '\n';
        }
    }
};

class TelegramObserver : public IOrderObserver {
public:
    void onOrderChanged(const OrderEvent& event) override {
        if (event.currentStatus == OrderStatus::Shipped) {
            std::cout << "[telegram] Your order is on its way\n";
        }
    }
};

class CrmObserver : public IOrderObserver {
public:
    void onOrderChanged(const OrderEvent& event) override {
        std::cout << "[crm] Updated order #" << event.order.id << " -> "
                  << statusToString(event.currentStatus) << '\n';
    }
};

class WarehouseObserver : public IOrderObserver {
public:
    void onOrderChanged(const OrderEvent& event) override {
        if (event.currentStatus == OrderStatus::Packed) {
            std::cout << "[warehouse] Picking task created for order #" << event.order.id << '\n';
        }
        else if (event.currentStatus == OrderStatus::Shipped) {
            std::cout << "[warehouse] Order #" << event.order.id << " handed to delivery\n";
        }
    }
};

class AnalyticsObserver : public IOrderObserver {
public:
    void onOrderChanged(const OrderEvent& event) override {
        std::cout << "[analytics] order_" << statusToString(event.currentStatus)
                  << " for #" << event.order.id << '\n';
    }
};

class LoyaltyObserver : public IOrderObserver {
public:
    void onOrderChanged(const OrderEvent& event) override {
        if (event.currentStatus == OrderStatus::Paid) {
            std::cout << "[loyalty] Accrued "
                      << static_cast<int>(event.order.amount / 10)
                      << " points\n";
        }
    }
};

class WebhookObserver : public IOrderObserver {
public:
    void onOrderChanged(const OrderEvent& event) override {
        std::cout << "[webhook] POST /orders: id=" << event.order.id
                  << ", state=" << statusToString(event.currentStatus) << '\n';
    }
};

// НОВОЕ ТРЕБОВАНИЕ: маркетинг захотел отправлять Push-уведомления.
// Добавляем класс, не меняя OrderService и существующих наблюдателей.
class PushObserver : public IOrderObserver {
public:
    void onOrderChanged(const OrderEvent& event) override {
        if (event.currentStatus == OrderStatus::Paid ||
            event.currentStatus == OrderStatus::Shipped) {
            std::cout << "[push] Notification sent to " << event.order.customer << '\n';
        }
    }
};

// OrderService отвечает только за бизнес-операцию и публикацию события.
// Он не знает, сколько подписчиков существует и что они делают.
class OrderService {
    InventoryService inventory_;
    PaymentService payment_;
    OrderEventBus& eventBus_;

public:
    explicit OrderService(OrderEventBus& eventBus) : eventBus_(eventBus) {}

    void placeOrder(Order& order) {
        inventory_.reserve(order);
        publishStatusChange(order, OrderStatus::Created);
    }

    void payOrder(Order& order) {
        payment_.charge(order);
        publishStatusChange(order, OrderStatus::Paid);
    }

    void packOrder(Order& order) {
        publishStatusChange(order, OrderStatus::Packed);
    }

    void shipOrder(Order& order) {
        publishStatusChange(order, OrderStatus::Shipped);
    }

    void cancelOrder(Order& order) {
        if (order.status == OrderStatus::Paid) {
            payment_.refund(order);
        }
        inventory_.release(order);
        publishStatusChange(order, OrderStatus::Cancelled);
    }

private:
    void publishStatusChange(Order& order, OrderStatus newStatus) {
        const OrderStatus previous = order.status;
        order.status = newStatus;

        OrderEvent event{order, previous, newStatus};
        eventBus_.notify(event);
    }
};

int main() {
    OrderEventBus eventBus;

    auto email = std::make_shared<EmailObserver>();
    auto sms = std::make_shared<SmsObserver>();
    auto telegram = std::make_shared<TelegramObserver>();
    auto crm = std::make_shared<CrmObserver>();
    auto warehouse = std::make_shared<WarehouseObserver>();
    auto analytics = std::make_shared<AnalyticsObserver>();
    auto loyalty = std::make_shared<LoyaltyObserver>();
    auto webhook = std::make_shared<WebhookObserver>();

    eventBus.attach(email);
    eventBus.attach(sms);
    eventBus.attach(telegram);
    eventBus.attach(crm);
    eventBus.attach(warehouse);
    eventBus.attach(analytics);
    eventBus.attach(loyalty);
    eventBus.attach(webhook);

    OrderService orders(eventBus);
    Order order{1001, "alice@example.com", 249.90};

    std::cout << "=== WITH OBSERVER: order lifecycle ===\n";
    orders.placeOrder(order);
    orders.payOrder(order);
    orders.packOrder(order);
    orders.shipOrder(order);

    std::cout << "\n=== Add a new integration at runtime ===\n";
    auto push = std::make_shared<PushObserver>();
    eventBus.attach(push); // Единственное действие для подключения нового канала.

    Order secondOrder{1002, "bob@example.com", 79.50};
    orders.placeOrder(secondOrder);
    orders.payOrder(secondOrder);
    orders.shipOrder(secondOrder);

    std::cout << "\n=== Unsubscribe an integration at runtime ===\n";
    eventBus.detach(sms);
    orders.cancelOrder(secondOrder);

    return 0;
}
