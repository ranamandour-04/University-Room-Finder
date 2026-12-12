#include <iostream>
#include <tuple>
#include <stdexcept>
#include <mutex>
#include "crow.h"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <algorithm>

using namespace std;

// ==========================================
// 1. STUDENT
// ==========================================

struct Student {
    int id;
    string name;
};

// Forward declaration
class Room;


// ==========================================
// 2. OBSERVER PATTERN
// ==========================================

// Observer Interface
class IObserver {
public:
    virtual void update(const Room& room) = 0;
    virtual ~IObserver() {}
};


// Subject Interface
class ISubject {
public:
    virtual void attach(IObserver* observer) = 0;
    virtual void detach(IObserver* observer) = 0;
    virtual void notify() = 0;
    virtual ~ISubject() {}
};


// Concrete Subject: Room
class Room : public ISubject {
private:
    int id;
    string building;
    string name;
    int capacity;
    bool available;

    vector<IObserver*> observers;

public:
    Room(int id, string building, string name, int capacity) {
        this->id = id;
        this->building = building;
        this->name = name;
        this->capacity = capacity;
        available = true;
    }

    string getBuilding() const { return building; }
    string getName() const { return name; }
    int getID() const {
        return id;
    }

    int getCapacity() const {
        return capacity;
    }

    bool isAvailable() const {
        return available;
    }

    void display() const {
        cout << "Room ID: " << id
            << " | Building: " << building
            << " | Room: " << name
            << " | Capacity: " << capacity
            << " | Status: "
            << (available ? "Available" : "Reserved")
            << endl;
    }

    // Subscribe an observer
    void attach(IObserver* observer) override {
        if (observer != nullptr &&
            find(observers.begin(), observers.end(), observer) == observers.end()) {
            observers.push_back(observer);
        }
    }

    // Unsubscribe an observer
    void detach(IObserver* observer) override {
        observers.erase(
            remove(observers.begin(), observers.end(), observer),
            observers.end()
        );
    }

    // Notify all subscribed students
    void notify() override {
        for (IObserver* observer : observers) {
            observer->update(*this);
        }
    }

    // Reserve the room
    bool reserve() {
        if (!available)
            return false;

        available = false;
        return true;
    }

    // Release the room and notify students
    void release() {
        available = true;
        notify();
    }
};


// Concrete Observer: StudentObserver
class StudentObserver : public IObserver {
private:
    Student student;
    vector<string> messages;

public:
    StudentObserver(int id, string name) {
        student.id = id;
        student.name = name;
    }

    string name() const { return student.name; }
    const vector<string>& notifications() const { return messages; }
    void update(const Room& room) override {
        messages.push_back("Room " + to_string(room.getID()) + " is now available!");
    }
};


// ==========================================
// 3. STRATEGY PATTERN
// ==========================================

// Strategy Interface
class IRoomAllocationStrategy {
public:
    virtual Room* chooseRoom(
        const vector<Room*>& rooms,
        int requiredCapacity
    ) = 0;

    virtual string getName() = 0;

    virtual ~IRoomAllocationStrategy() {}
};


// Strategy 1: First Available Room
class FirstAvailableStrategy : public IRoomAllocationStrategy {
public:
    Room* chooseRoom(
        const vector<Room*>& rooms,
        int requiredCapacity
    ) override {

        for (Room* room : rooms) {
            if (room->isAvailable() &&
                room->getCapacity() >= requiredCapacity) {
                return room;
            }
        }

        return nullptr;
    }

    string getName() override {
        return "First Available";
    }
};


// Strategy 2: Best Fit Room
class BestFitStrategy : public IRoomAllocationStrategy {
public:
    Room* chooseRoom(
        const vector<Room*>& rooms,
        int requiredCapacity
    ) override {

        Room* bestRoom = nullptr;

        for (Room* room : rooms) {
            if (room->isAvailable() &&
                room->getCapacity() >= requiredCapacity) {

                if (bestRoom == nullptr ||
                    room->getCapacity() < bestRoom->getCapacity()) {

                    bestRoom = room;
                }
            }
        }

        return bestRoom;
    }

    string getName() override {
        return "Best Fit";
    }
};


// ==========================================
// 4. RESERVATION
// ==========================================

struct Reservation {
    int id;
    int studentID;
    int roomID;
    string purpose;
};


// ==========================================
// 5. SINGLETON PATTERN
// ==========================================

class ReservationManager {
private:

    // Store rooms, students and reservations
    map<int, Room> rooms;
    map<int, StudentObserver> students;
    map<int, Reservation> reservations;

    // Current allocation strategy
    unique_ptr<IRoomAllocationStrategy> strategy;

    int nextReservationID = 1001;


    // Private constructor: Singleton
    ReservationManager() {

        // Sample rooms
        rooms.emplace(101, Room(101, "Engineering", "E101", 30));
        rooms.emplace(102, Room(102, "Engineering", "E202", 50));
        rooms.emplace(201, Room(201, "Main Building", "M105", 20));
        rooms.emplace(202, Room(202, "Main Building", "M210", 40));

        // Default strategy
        strategy = make_unique<FirstAvailableStrategy>();
    }


    // Get pointers to all rooms
    vector<Room*> getRoomPointers() {
        vector<Room*> result;

        for (auto& pair : rooms) {
            result.push_back(&pair.second);
        }

        return result;
    }


public:

    // Prevent copying the Singleton
    ReservationManager(const ReservationManager&) = delete;
    ReservationManager& operator=(const ReservationManager&) = delete;


    // Return the only instance
    static ReservationManager& getInstance() {
        static ReservationManager instance;
        return instance;
    }


    using J = crow::json::wvalue;

    J state() {
        J out;
        vector<J> roomList, studentList, reservationList;
        for (auto& [id, r] : rooms) {
            J x;
            x["id"] = id;
            x["building"] = r.getBuilding();
            x["name"] = r.getName();
            x["capacity"] = r.getCapacity();
            x["available"] = r.isAvailable();
            roomList.push_back(std::move(x));
        }
        for (auto& [id, student] : students) {
            J x;
            x["id"] = id;
            x["name"] = student.name();
            x["notifications"] = student.notifications();
            studentList.push_back(std::move(x));
        }
        for (auto& [id, r] : reservations) {
            J x;
            x["id"] = id;
            x["studentID"] = r.studentID;
            x["roomID"] = r.roomID;
            x["purpose"] = r.purpose;
            reservationList.push_back(std::move(x));
        }
        out["rooms"] = std::move(roomList);
        out["students"] = std::move(studentList);
        out["reservations"] = std::move(reservationList);
        out["strategy"] = strategy->getName();
        return out;
    }

    void addStudent(int id, string name) {
        if (id <= 0) throw runtime_error("Student ID must be positive");
        if (name.find_first_not_of(" \t\r\n") == string::npos)
            throw runtime_error("Student name is required");
        if (students.count(id)) throw runtime_error("Student ID already exists");
        students.try_emplace(id, id, name);
    }

    void changeStrategy(int choice) {
        if (choice == 1) strategy = make_unique<FirstAvailableStrategy>();
        else if (choice == 2) strategy = make_unique<BestFitStrategy>();
        else throw runtime_error("Invalid strategy");
    }

    J reserveRoom(int sid, int capacity, string purpose) {
        if (!students.count(sid)) throw runtime_error("Student not found");
        if (capacity <= 0) throw runtime_error("Capacity must be positive");
        if (purpose.find_first_not_of(" \t\r\n") == string::npos)
            throw runtime_error("Purpose is required");

        // Strategy selects the room; the manager creates the reservation.
        Room* room = strategy->chooseRoom(getRoomPointers(), capacity);
        if (!room || !room->reserve())
            throw runtime_error("No suitable room available");
        int id = nextReservationID++;
        reservations.emplace(id, Reservation{id, sid, room->getID(), purpose});

        J result;
        result["reservationID"] = id;
        result["roomID"] = room->getID();
        result["roomName"] = room->getName();
        result["roomCapacity"] = room->getCapacity();
        result["requiredCapacity"] = capacity;
        result["strategy"] = strategy->getName();
        return result;
    }

    void cancelReservation(int id, int sid) {
        auto it = reservations.find(id);
        if (it == reservations.end()) throw runtime_error("Reservation not found");
        if (it->second.studentID != sid)
            throw runtime_error("Reservation does not belong to this student");
        // Releasing the room triggers the Observer pattern.
        rooms.at(it->second.roomID).release();
        reservations.erase(it);
    }

    void subscribeStudent(int sid, int rid) {
        if (!students.count(sid)) throw runtime_error("Student not found");
        if (!rooms.count(rid)) throw runtime_error("Room not found");
        rooms.at(rid).attach(&students.at(sid));
    }

};
int main(){
    crow::SimpleApp app; auto& m=ReservationManager::getInstance(); std::mutex lock;
    CROW_ROUTE(app,"/")([]{ crow::response r; r.set_static_file_info("frontend/index.html"); return r; });
    CROW_ROUTE(app,"/style.css")([]{ crow::response r; r.set_static_file_info("frontend/style.css"); return r; });
    CROW_ROUTE(app,"/app.js")([]{ crow::response r; r.set_static_file_info("frontend/app.js"); return r; });
    CROW_ROUTE(app,"/api/state")([&]{ std::lock_guard<std::mutex> guard(lock); return m.state(); });
    CROW_ROUTE(app,"/api/action").methods(crow::HTTPMethod::POST)([&](const crow::request& req){
        std::lock_guard<std::mutex> guard(lock); crow::json::wvalue result;
        try { auto j=crow::json::load(req.body); if(!j) throw runtime_error("Invalid JSON"); string action=j["action"].s();
            if(action=="register") m.addStudent(j["studentID"].i(),j["name"].s());
            else if(action=="strategy") m.changeStrategy(j["choice"].i());
            else if(action=="reserve") result=m.reserveRoom(j["studentID"].i(),j["capacity"].i(),j["purpose"].s());
            else if(action=="cancel") m.cancelReservation(j["reservationID"].i(),j["studentID"].i());
            else if(action=="subscribe") m.subscribeStudent(j["studentID"].i(),j["roomID"].i());
            else throw runtime_error("Unknown action"); result["message"]="Success"; return crow::response(200,result);
        } catch(const std::exception& e){ result["message"]=e.what(); return crow::response(400,result); }
    });
    app.bindaddr("127.0.0.1").port(8080).run();
}
