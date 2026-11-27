#include <iostream>
#include <stdexcept>
#include <string>

// Демонстрационная система интернет-магазина.
// Один заказ проходит несколько этапов, а разные подсистемы
// должны реагировать на изменение его статуса.

enum class OrderStatus {
    Created,
    Paid,
    Packed,
    Shipped,
    Cancelled
};

struct Order {
    int id{};
    std::string customer;
    double amount{};
    OrderStatus status{OrderStatus::Created};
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

// Конкретные сервисы, которые нужны магазину.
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

class EmailService {
public:
    void send(const Order& order, const std::string& message) {
        std::cout << "[email] To " << order.customer << ": " << message << '\n';
    }
};

class SmsService {
public:
    void send(const Order& order, const std::string& message) {
        // Имитация отказа внешнего SMS-шлюза для второго клиента.
        if (order.customer == "bob@example.com") {
            throw std::runtime_error("SMS gateway is unavailable");
        }
        std::cout << "[sms] To " << order.customer << ": " << message << '\n';
    }
};

class TelegramService {
public:
    void send(const Order& order, const std::string& message) {
        std::cout << "[telegram] To " << order.customer << ": " << message << '\n';
    }
};

class CrmService {
public:
    void update(const Order& order) {
        std::cout << "[crm] Updated order #" << order.id << " -> "
                  << statusToString(order.status) << '\n';
    }
};

class WarehouseService {
public:
    void createPickingTask(const Order& order) {
        std::cout << "[warehouse] Picking task created for order #" << order.id << '\n';
    }
    void sendToDelivery(const Order& order) {
        std::cout << "[warehouse] Order #" << order.id << " handed to delivery\n";
    }
};

class AnalyticsService {
public:
    void track(const Order& order, const std::string& eventName) {
        std::cout << "[analytics] " << eventName << " for order #" << order.id << '\n';
    }
};

class LoyaltyService {
public:
    void accrue(const Order& order) {
        std::cout << "[loyalty] Accrued " << static_cast<int>(order.amount / 10)
                  << " points for order #" << order.id << '\n';
    }
};

class WebhookService {
public:
    void send(const Order& order) {
        std::cout << "[webhook] POST /orders: id=" << order.id
                  << ", status=" << statusToString(order.status) << '\n';
    }
};

struct OrderConfig {
    bool email = true;
    bool sms = true;
    bool telegram = false;
    bool crm = true;
    bool analytics = true;
    bool loyalty = true;
    bool webhook = true;
};

// ПРОБЛЕМА: OrderService одновременно управляет заказом,
// знает обо всех интеграциях и решает, кому отправлять уведомления.
class OrderService {
    InventoryService inventory_;
    PaymentService payment_;
    EmailService email_;
    SmsService sms_;
    TelegramService telegram_;
    CrmService crm_;
    WarehouseService warehouse_;
    AnalyticsService analytics_;
    LoyaltyService loyalty_;
    WebhookService webhook_;

    OrderConfig config_;

    // ПРОБЛЕМА: правила реакции на статусы собраны в одном месте.
    // Добавление нового статуса или интеграции раздувает этот switch.
    void processStatusChange(const Order& order, OrderStatus previousStatus) {
        switch (order.status) {
        case OrderStatus::Created:
            if (config_.email) email_.send(order, "Your order has been created");
            if (config_.crm) crm_.update(order);
            if (config_.analytics) analytics_.track(order, "order_created");
            if (config_.webhook) webhook_.send(order);
            break;

        case OrderStatus::Paid:
            if (config_.email) email_.send(order, "Payment received");
            if (config_.sms) sms_.send(order, "Payment received");
            if (config_.crm) crm_.update(order);
            if (config_.analytics) analytics_.track(order, "order_paid");
            if (config_.loyalty) loyalty_.accrue(order);
            if (config_.webhook) webhook_.send(order);
            break;

        case OrderStatus::Packed:
            warehouse_.createPickingTask(order);
            if (config_.email) email_.send(order, "Your order is packed");
            if (config_.crm) crm_.update(order);
            if (config_.analytics) analytics_.track(order, "order_packed");
            if (config_.webhook) webhook_.send(order);
            break;

        case OrderStatus::Shipped:
            warehouse_.sendToDelivery(order);
            if (config_.email) email_.send(order, "Your order has been shipped");
            if (config_.sms) sms_.send(order, "Your order has been shipped");
            if (config_.telegram) telegram_.send(order, "Your order is on its way");
            if (config_.crm) crm_.update(order);
            if (config_.analytics) analytics_.track(order, "order_shipped");
            if (config_.webhook) webhook_.send(order);
            break;

        case OrderStatus::Cancelled:
            inventory_.release(order);
            if (previousStatus == OrderStatus::Paid) payment_.refund(order);
            if (config_.email) email_.send(order, "Your order was cancelled");
            if (config_.sms) sms_.send(order, "Your order was cancelled");
            if (config_.crm) crm_.update(order);
            if (config_.analytics) analytics_.track(order, "order_cancelled");
            if (config_.webhook) webhook_.send(order);
            break;
        }
    }

public:
    explicit OrderService(OrderConfig config = {}) : config_(config) {}

    void placeOrder(Order& order) {
        inventory_.reserve(order);
        order.status = OrderStatus::Created;
        processStatusChange(order, OrderStatus::Created);
    }

    void changeStatus(Order& order, OrderStatus newStatus) {
        const OrderStatus oldStatus = order.status;
        if (newStatus == OrderStatus::Paid) {
            payment_.charge(order);
        }
        order.status = newStatus;
        processStatusChange(order, oldStatus);
    }

    // ПРОБЛЕМА РАСШИРЕНИЯ:
    // Чтобы добавить Push, нужно добавить PushService, поле конфигурации,
    // зависимость в OrderService и вызовы в нужные ветки switch.
    // Аналогичные изменения повторяются для каждой новой интеграции.
};

int main() {
    OrderConfig config;
    config.telegram = true;

    OrderService orders(config);
    Order order{1001, "alice@example.com", 249.90};

    std::cout << "=== WITHOUT OBSERVER: order lifecycle ===\n";
    try {
        orders.placeOrder(order);
        orders.changeStatus(order, OrderStatus::Paid);
        orders.changeStatus(order, OrderStatus::Packed);
        orders.changeStatus(order, OrderStatus::Shipped);
    }
    catch (const std::exception& e) {
        // Один сбой прерывает весь текущий сценарий обработки.
        std::cerr << "[ORDER PROCESSING FAILED] " << e.what() << '\n';
    }

    std::cout << "\n=== Demonstrating a failing SMS integration ===\n";
    Order secondOrder{1002, "bob@example.com", 79.50};
    try {
        orders.placeOrder(secondOrder);
        orders.changeStatus(secondOrder, OrderStatus::Paid);
    }
    catch (const std::exception& e) {
        std::cerr << "[ORDER PROCESSING FAILED] " << e.what() << '\n';
        std::cerr << "[PROBLEM] Later integrations for this event were not executed.\n";
    }

    return 0;
}
