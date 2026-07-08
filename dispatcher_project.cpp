#include <iostream>
#include <vector>
#include <unordered_map>
#include <queue>
#include <string>
#include <memory>
#include <climits>
#include <algorithm>
#include <iomanip>

// ==========================================
// 1. ENUMS & BASIC DATA STRUCTURES
// ==========================================

enum class Severity { MINOR = 1, SERIOUS = 2, CRITICAL = 3 };
enum class VehicleType { AMBULANCE, FIRE_TRUCK, POLICE_CAR };

std::string severityToString(Severity s) {
    switch (s) {
        case Severity::MINOR: return "MINOR";
        case Severity::SERIOUS: return "SERIOUS";
        case Severity::CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

std::string vehicleTypeToString(VehicleType t) {
    switch (t) {
        case VehicleType::AMBULANCE: return "Ambulance";
        case VehicleType::FIRE_TRUCK: return "Fire Truck";
        case VehicleType::POLICE_CAR: return "Police Car";
        default: return "Unknown";
    }
}

struct Edge {
    int destination;
    int weight; // Travel time in minutes
};

struct PathResult {
    int totalDistance;
    std::vector<int> path;
};

struct Incident {
    int id;
    int locationNode;
    Severity severity;
    VehicleType typeNeeded;
    int assignedVehicleId = -1;

    // Max-Heap comparator: Highest severity comes first
    bool operator<(const Incident& other) const {
        return static_cast<int>(severity) < static_cast<int>(other.severity);
    }
};

// ==========================================
// 2. THE CITY GRAPH & DIJKSTRA'S ENGINE
// ==========================================

class CityGraph {
private:
    std::unordered_map<int, std::vector<Edge>> adjList;

public:
    void addRoad(int source, int dest, int travelTime, bool isBidirectional = true) {
        adjList[source].push_back({dest, travelTime});
        if (isBidirectional) {
            adjList[dest].push_back({source, travelTime});
        }
    }

    void updateRoadCondition(int source, int dest, int newTravelTime) {
        bool found = false;
        for (auto& edge : adjList[source]) {
            if (edge.destination == dest) {
                edge.weight = newTravelTime;
                found = true;
                break;
            }
        }
        for (auto& edge : adjList[dest]) {
            if (edge.destination == source) {
                edge.weight = newTravelTime;
                break;
            }
        }
        if (found) {
            std::cout << "[ROAD CONDITION] Traffic updated on road (" << source << " <-> " 
                      << dest << "). New travel time: " << (newTravelTime >= 999 ? "BLOCKED" : std::to_string(newTravelTime) + " mins") << "\n";
        }
    }

    PathResult findShortestPath(int startNode, int endNode) {
        std::unordered_map<int, int> distances;
        std::unordered_map<int, int> predecessors;
        for (const auto& pair : adjList) {
            distances[pair.first] = INT_MAX;
        }
        distances[startNode] = 0;

        // Min-Heap priority queue for Dijkstra: {distance, node}
        std::priority_queue<std::pair<int, int>, std::vector<std::pair<int, int>>, std::greater<std::pair<int, int>>> pq;
        pq.push({0, startNode});

        while (!pq.empty()) {
            int currentDist = pq.top().first;
            int currentNode = pq.top().second;
            pq.pop();

            if (currentDist > distances[currentNode]) continue;
            if (currentNode == endNode) break;

            for (const auto& edge : adjList[currentNode]) {
                if (edge.weight >= 999) continue; // Impassable roadblock

                int newDist = currentDist + edge.weight;
                if (newDist < distances[edge.destination]) {
                    distances[edge.destination] = newDist;
                    predecessors[edge.destination] = currentNode;
                    pq.push({newDist, edge.destination});
                }
            }
        }

        PathResult result;
        result.totalDistance = distances[endNode];

        if (distances[endNode] == INT_MAX) {
            return result; // No path found
        }

        // Reconstruct path backwards
        for (int at = endNode; at != startNode; at = predecessors[at]) {
            result.path.push_back(at);
        }
        result.path.push_back(startNode);
        std::reverse(result.path.begin(), result.path.end());

        return result;
    }
};

// ==========================================
// 3. POLYMORPHIC VEHICLE FLEET
// ==========================================

class Vehicle {
protected:
    int id;
    std::string plateNumber;
public:
    int currentLocationNode;
    bool isAvailable;
    Incident currentIncident;

    Vehicle(int id, std::string plate, int startNode) 
        : id(id), plateNumber(plate), currentLocationNode(startNode), isAvailable(true) {}
    
    virtual ~Vehicle() = default;
    
    int getId() const { return id; }
    std::string getPlate() const { return plateNumber; }
    virtual VehicleType getType() const = 0;
};

class Ambulance : public Vehicle {
public:
    Ambulance(int id, std::string plate, int startNode) : Vehicle(id, plate, startNode) {}
    VehicleType getType() const override { return VehicleType::AMBULANCE; }
};

class FireTruck : public Vehicle {
public:
    FireTruck(int id, std::string plate, int startNode) : Vehicle(id, plate, startNode) {}
    VehicleType getType() const override { return VehicleType::FIRE_TRUCK; }
};

class PoliceCar : public Vehicle {
public:
    PoliceCar(int id, std::string plate, int startNode) : Vehicle(id, plate, startNode) {}
    VehicleType getType() const override { return VehicleType::POLICE_CAR; }
};

// ==========================================
// 4. THE DISPATCH & TRIAGE MANAGER
// ==========================================

class DispatchSystem {
private:
    CityGraph& cityGraph;
    std::priority_queue<Incident> incidentQueue;
    std::vector<std::shared_ptr<Vehicle>> fleet;
    int incidentIdCounter = 0;

public:
    DispatchSystem(CityGraph& graph) : cityGraph(graph) {}

    void registerVehicle(std::shared_ptr<Vehicle> v) {
        fleet.push_back(v);
        std::cout << "[SYSTEM] Registered " << vehicleTypeToString(v->getType()) 
                  << " (" << v->getPlate() << ") at Node " << v->currentLocationNode << "\n";
    }

    void reportIncident(int node, Severity sev, VehicleType type) {
        incidentIdCounter++;
        Incident newIncident{incidentIdCounter, node, sev, type};
        incidentQueue.push(newIncident);
        
        std::cout << "\n----------------------------------------------------\n";
        std::cout << "[EMERGENCY CALL] Incident #" << newIncident.id 
                  << " reported at Node " << node << " | Severity: " << severityToString(sev) 
                  << " | Requires: " << vehicleTypeToString(type) << "\n";
        std::cout << "----------------------------------------------------\n";
        
        processQueue();
    }

    void processQueue() {
        while (!incidentQueue.empty()) {
            Incident topIncident = incidentQueue.top();
            
            // 1. Try to find the closest available vehicle using Dijkstra
            std::shared_ptr<Vehicle> bestVehicle = nullptr;
            PathResult bestPath;
            bestPath.totalDistance = INT_MAX;

            for (auto& v : fleet) {
                if (v->isAvailable && v->getType() == topIncident.typeNeeded) {
                    PathResult path = cityGraph.findShortestPath(v->currentLocationNode, topIncident.locationNode);
                    if (path.totalDistance < bestPath.totalDistance) {
                        bestPath = path;
                        bestVehicle = v;
                    }
                }
            }

            if (bestVehicle != nullptr) {
                incidentQueue.pop();
                dispatchVehicle(bestVehicle, topIncident, bestPath);
            } 
            // 2. PREEMPTION ENGINE: If CRITICAL and no vehicle is free, hijack from a MINOR incident
            else if (topIncident.severity == Severity::CRITICAL) {
                if (attemptPreemption(topIncident)) {
                    incidentQueue.pop(); // Successfully preempted
                } else {
                    std::cout << "[WARNING] No units available to preempt for Critical Incident #" << topIncident.id << "! Keep holding.\n";
                    break;
                }
            } else {
                std::cout << "[QUEUE] All matching units busy. Incident #" << topIncident.id << " remains queued.\n";
                break;
            }
        }
    }

    void completeMission(int vehicleId) {
        for (auto& v : fleet) {
            if (v->getId() == vehicleId && !v->isAvailable) {
                std::cout << "\n[SUCCESS] Vehicle " << v->getPlate() << " completed Incident #" 
                          << v->currentIncident.id << ". Now available at Node " << v->currentLocationNode << ".\n";
                v->isAvailable = true;
                v->currentIncident = {-1, -1, Severity::MINOR, VehicleType::AMBULANCE, -1};
                processQueue(); // Check if any queued incidents can now be handled
                return;
            }
        }
    }

private:
    bool attemptPreemption(const Incident& criticalIncident) {
        for (auto& v : fleet) {
            if (!v->isAvailable && v->getType() == criticalIncident.typeNeeded && 
                v->currentIncident.severity == Severity::MINOR) {
                
                std::cout << "\n>>> [PREEMPTION TRIGGERED] Hijacking Vehicle " << v->getPlate() 
                          << " from Minor Incident #" << v->currentIncident.id << "!\n";

                // Re-queue the aborted minor incident
                Incident abortedIncident = v->currentIncident;
                abortedIncident.assignedVehicleId = -1;
                incidentQueue.push(abortedIncident);
                std::cout << ">>> [RE-QUEUED] Minor Incident #" << abortedIncident.id << " returned to priority queue.\n";

                // Calculate path from vehicle's current location to the new critical incident
                PathResult newPath = cityGraph.findShortestPath(v->currentLocationNode, criticalIncident.locationNode);
                dispatchVehicle(v, criticalIncident, newPath);
                return true;
            }
        }
        return false;
    }

    void dispatchVehicle(std::shared_ptr<Vehicle> v, Incident incident, const PathResult& path) {
        v->isAvailable = false;
        incident.assignedVehicleId = v->getId();
        v->currentIncident = incident;
        v->currentLocationNode = incident.locationNode; // Vehicle moves to site

        std::cout << "[DISPATCH] " << vehicleTypeToString(v->getType()) << " (" << v->getPlate() 
                  << ") assigned to Incident #" << incident.id << ".\n";
        std::cout << "           Route: ";
        for (size_t i = 0; i < path.path.size(); ++i) {
            std::cout << path.path[i] << (i < path.path.size() - 1 ? " -> " : "");
        }
        std::cout << " | Estimated Travel Time: " << path.totalDistance << " mins.\n";
    }
};

// ==========================================
// 5. SIMULATION & TEST DRIVER (MAIN)
// ==========================================

int main() {
    std::cout << "====================================================\n";
    std::cout << "   DYNAMIC EMERGENCY RESPONSE DISPATCHER (C++)      \n";
    std::cout << "====================================================\n\n";

    // 1. Build City Network (6-Node Grid)
    CityGraph city;
    city.addRoad(1, 2, 4);
    city.addRoad(1, 3, 2);
    city.addRoad(2, 3, 1);
    city.addRoad(2, 4, 5);
    city.addRoad(3, 5, 8);
    city.addRoad(4, 5, 2);
    city.addRoad(4, 6, 6);
    city.addRoad(5, 6, 3);

    DispatchSystem dispatcher(city);

    // 2. Register Fleet
    auto amb1 = std::make_shared<Ambulance>(101, "AMB-101", 1); // Stationed at Node 1
    auto amb2 = std::make_shared<Ambulance>(102, "AMB-102", 6); // Stationed at Node 6
    auto fire1 = std::make_shared<FireTruck>(201, "FIR-201", 3); // Stationed at Node 3
    
    dispatcher.registerVehicle(amb1);
    dispatcher.registerVehicle(amb2);
    dispatcher.registerVehicle(fire1);

    // 3. Scenario A: Standard Dispatch (Closest Vehicle Selection)
    // Report a Minor incident at Node 4. AMB-101 (at Node 1) should take path 1->3->2->4 (8 mins) or similar.
    dispatcher.reportIncident(4, Severity::MINOR, VehicleType::AMBULANCE);

    // Report a Serious incident at Node 5. AMB-102 (at Node 6) should take path 6->5 (3 mins).
    dispatcher.reportIncident(5, Severity::SERIOUS, VehicleType::AMBULANCE);

    // 4. Scenario B: Preemption in Action
    // All ambulances are now busy! Now a CRITICAL incident happens at Node 2.
    // The system should hijack AMB-101 from its MINOR incident and send it to Node 2!
    dispatcher.reportIncident(2, Severity::CRITICAL, VehicleType::AMBULANCE);

    // 5. Scenario C: Dynamic Road Conditions (Traffic / Roadblock)
    std::cout << "\n====================================================\n";
    std::cout << "   SIMULATING REAL-TIME ROADBLOCK (NODE 3 <-> 5)   \n";
    std::cout << "====================================================\n";
    // A road collapses between 3 and 5. Set weight to 999 (Blocked).
    city.updateRoadCondition(3, 5, 999);

    // Report a Fire incident at Node 5. Fire Truck at Node 3 must now route AROUND the block!
    dispatcher.reportIncident(5, Severity::SERIOUS, VehicleType::FIRE_TRUCK);

    // 6. Complete a mission to see queued tasks process
    dispatcher.completeMission(102); // AMB-102 finishes critical mission, automatically picks up the re-queued minor one

    std::cout << "\nSimulation completed successfully.\n";
    return 0;
}