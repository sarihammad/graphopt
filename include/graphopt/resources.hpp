#pragma once

#include <vector>
#include <unordered_map>
#include <queue>
#include <set>

namespace graphopt {

struct TimeSlot {
    double start_time;
    double end_time;
    int resource_id;
    
    TimeSlot(double start, double end, int resource) 
        : start_time(start), end_time(end), resource_id(resource) {}
    
    bool overlaps(const TimeSlot& other) const {
        return !(end_time <= other.start_time || start_time >= other.end_time);
    }
    
    bool operator<(const TimeSlot& other) const {
        return start_time < other.start_time;
    }
};

class ResourceManager {
public:
    ResourceManager() = default;
    explicit ResourceManager(const std::vector<int>& executors_per_device);
    
    // Resource management
    void add_device(int device_id, int num_executors);
    void set_executors(int device_id, int num_executors);
    int get_num_executors(int device_id) const;
    
    // Scheduling operations
    double find_earliest_start_time(int device_id, double duration, double ready_time = 0.0) const;
    void reserve_slot(int device_id, double start_time, double end_time);
    void release_slot(int device_id, double start_time, double end_time);
    
    // Transfer resource management (for I/O overlap)
    void add_transfer_resource(int from_device, int to_device, double bandwidth_mbps);
    double find_earliest_transfer_time(int from_device, int to_device, 
                                      double transfer_time, double ready_time = 0.0) const;
    void reserve_transfer_slot(int from_device, int to_device, 
                              double start_time, double end_time);
    
    // Query operations
    bool is_device_available(int device_id, double start_time, double end_time) const;
    bool is_transfer_available(int from_device, int to_device, 
                              double start_time, double end_time) const;
    
    // Statistics
    double get_device_utilization(int device_id) const;
    double get_total_utilization() const;
    std::vector<TimeSlot> get_device_schedule(int device_id) const;
    
    // Clear
    void clear();
    
private:
    std::unordered_map<int, int> executors_per_device_;
    std::unordered_map<int, std::set<TimeSlot>> device_schedules_;
    std::unordered_map<std::pair<int, int>, std::set<TimeSlot>> transfer_schedules_;
    
    // Helper functions
    bool has_conflict(const std::set<TimeSlot>& schedule, 
                     double start_time, double end_time) const;
    void insert_slot(std::set<TimeSlot>& schedule, 
                    double start_time, double end_time, int resource_id);
};

class ResourceAllocator {
public:
    ResourceAllocator() = default;
    explicit ResourceAllocator(const std::vector<int>& executors_per_device);
    
    // Allocate resources for a task
    struct Allocation {
        int device_id;
        double start_time;
        double end_time;
        bool success;
        
        Allocation() : device_id(-1), start_time(0.0), end_time(0.0), success(false) {}
        Allocation(int device, double start, double end) 
            : device_id(device), start_time(start), end_time(end), success(true) {}
    };
    
    Allocation allocate_task(int preferred_device, double duration, 
                           double ready_time = 0.0) const;
    
    // Allocate transfer resources
    Allocation allocate_transfer(int from_device, int to_device, 
                               double transfer_time, double ready_time = 0.0) const;
    
    // Resource management
    void add_device(int device_id, int num_executors);
    void add_transfer_resource(int from_device, int to_device, double bandwidth_mbps);
    
    // Statistics
    double get_utilization() const;
    
private:
    ResourceManager resource_manager_;
};

} // namespace graphopt
