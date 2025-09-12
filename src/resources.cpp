#include "graphopt/resources.hpp"
#include <algorithm>
#include <stdexcept>

namespace graphopt {

ResourceManager::ResourceManager() = default;

ResourceManager::ResourceManager(const std::vector<int>& executors_per_device) {
    for (size_t i = 0; i < executors_per_device.size(); ++i) {
        add_device(static_cast<int>(i), executors_per_device[i]);
    }
}

void ResourceManager::add_device(int device_id, int num_executors) {
    executors_per_device_[device_id] = num_executors;
    device_schedules_[device_id] = std::set<TimeSlot>();
}

void ResourceManager::set_executors(int device_id, int num_executors) {
    auto it = executors_per_device_.find(device_id);
    if (it == executors_per_device_.end()) {
        throw std::invalid_argument("Device " + std::to_string(device_id) + " not found");
    }
    it->second = num_executors;
}

int ResourceManager::get_num_executors(int device_id) const {
    auto it = executors_per_device_.find(device_id);
    if (it == executors_per_device_.end()) {
        return 0;
    }
    return it->second;
}

double ResourceManager::find_earliest_start_time(int device_id, double duration, double ready_time) const {
    auto it = device_schedules_.find(device_id);
    if (it == device_schedules_.end()) {
        return ready_time;
    }
    
    const std::set<TimeSlot>& schedule = it->second;
    int num_executors = get_num_executors(device_id);
    
    if (num_executors <= 0) {
        return ready_time;
    }
    
    // Find earliest time when at least one executor is available
    double current_time = ready_time;
    
    while (true) {
        int available_executors = num_executors;
        
        // Count how many executors are busy at current_time
        for (const auto& slot : schedule) {
            if (slot.start_time < current_time + duration && slot.end_time > current_time) {
                available_executors--;
            }
        }
        
        if (available_executors > 0) {
            return current_time;
        }
        
        // Find next available time
        double next_available = current_time + duration;
        for (const auto& slot : schedule) {
            if (slot.start_time > current_time && slot.start_time < next_available) {
                next_available = slot.start_time;
            }
        }
        
        current_time = next_available;
    }
}

void ResourceManager::reserve_slot(int device_id, double start_time, double end_time) {
    auto it = device_schedules_.find(device_id);
    if (it == device_schedules_.end()) {
        throw std::invalid_argument("Device " + std::to_string(device_id) + " not found");
    }
    
    insert_slot(it->second, start_time, end_time, device_id);
}

void ResourceManager::release_slot(int device_id, double start_time, double end_time) {
    auto it = device_schedules_.find(device_id);
    if (it == device_schedules_.end()) {
        return;
    }
    
    std::set<TimeSlot>& schedule = it->second;
    auto slot_it = schedule.find(TimeSlot(start_time, end_time, device_id));
    if (slot_it != schedule.end()) {
        schedule.erase(slot_it);
    }
}

void ResourceManager::add_transfer_resource(int from_device, int to_device, double bandwidth_mbps) {
    // For now, we'll use a simple model where transfer resources are unlimited
    // In a more sophisticated implementation, this would track transfer bandwidth
}

double ResourceManager::find_earliest_transfer_time(int from_device, int to_device,
                                                   double transfer_time, double ready_time) const {
    if (from_device == to_device) {
        return ready_time; // No transfer needed
    }
    
    // For now, assume transfer resources are always available
    // In a more sophisticated implementation, this would check transfer schedules
    return ready_time;
}

void ResourceManager::reserve_transfer_slot(int from_device, int to_device,
                                           double start_time, double end_time) {
    // For now, no-op since we assume unlimited transfer resources
    // In a more sophisticated implementation, this would track transfer schedules
}

bool ResourceManager::is_device_available(int device_id, double start_time, double end_time) const {
    auto it = device_schedules_.find(device_id);
    if (it == device_schedules_.end()) {
        return false;
    }
    
    return !has_conflict(it->second, start_time, end_time);
}

bool ResourceManager::is_transfer_available(int from_device, int to_device,
                                           double start_time, double end_time) const {
    // For now, assume transfer resources are always available
    return true;
}

double ResourceManager::get_device_utilization(int device_id) const {
    auto it = device_schedules_.find(device_id);
    if (it == device_schedules_.end()) {
        return 0.0;
    }
    
    const std::set<TimeSlot>& schedule = it->second;
    if (schedule.empty()) {
        return 0.0;
    }
    
    // Find the time range
    double start_time = schedule.begin()->start_time;
    double end_time = schedule.rbegin()->end_time;
    double total_time = end_time - start_time;
    
    if (total_time <= 0.0) {
        return 0.0;
    }
    
    // Calculate busy time
    double busy_time = 0.0;
    for (const auto& slot : schedule) {
        busy_time += slot.end_time - slot.start_time;
    }
    
    return busy_time / total_time;
}

double ResourceManager::get_total_utilization() const {
    if (device_schedules_.empty()) {
        return 0.0;
    }
    
    double total_utilization = 0.0;
    int num_devices = 0;
    
    for (const auto& pair : device_schedules_) {
        total_utilization += get_device_utilization(pair.first);
        num_devices++;
    }
    
    return (num_devices > 0) ? (total_utilization / num_devices) : 0.0;
}

std::vector<TimeSlot> ResourceManager::get_device_schedule(int device_id) const {
    auto it = device_schedules_.find(device_id);
    if (it == device_schedules_.end()) {
        return {};
    }
    
    std::vector<TimeSlot> result(it->second.begin(), it->second.end());
    return result;
}

void ResourceManager::clear() {
    device_schedules_.clear();
    transfer_schedules_.clear();
    executors_per_device_.clear();
}

bool ResourceManager::has_conflict(const std::set<TimeSlot>& schedule,
                                  double start_time, double end_time) const {
    for (const auto& slot : schedule) {
        if (slot.overlaps(TimeSlot(start_time, end_time, 0))) {
            return true;
        }
    }
    return false;
}

void ResourceManager::insert_slot(std::set<TimeSlot>& schedule,
                                 double start_time, double end_time, int resource_id) {
    schedule.insert(TimeSlot(start_time, end_time, resource_id));
}

// ResourceAllocator implementation

ResourceAllocator::ResourceAllocator() = default;

ResourceAllocator::ResourceAllocator(const std::vector<int>& executors_per_device)
    : resource_manager_(executors_per_device) {}

ResourceAllocator::Allocation ResourceAllocator::allocate_task(int preferred_device, double duration,
                                                              double ready_time) const {
    // Try preferred device first
    if (resource_manager_.is_device_available(preferred_device, ready_time, ready_time + duration)) {
        double start_time = resource_manager_.find_earliest_start_time(preferred_device, duration, ready_time);
        return Allocation(preferred_device, start_time, start_time + duration);
    }
    
    // Try other devices
    for (const auto& pair : resource_manager_.device_schedules_) {
        int device_id = pair.first;
        if (device_id != preferred_device) {
            double start_time = resource_manager_.find_earliest_start_time(device_id, duration, ready_time);
            if (start_time < ready_time + duration) {
                return Allocation(device_id, start_time, start_time + duration);
            }
        }
    }
    
    // No device available
    return Allocation();
}

ResourceAllocator::Allocation ResourceAllocator::allocate_transfer(int from_device, int to_device,
                                                                  double transfer_time, double ready_time) const {
    if (from_device == to_device) {
        return Allocation(from_device, ready_time, ready_time);
    }
    
    double start_time = resource_manager_.find_earliest_transfer_time(from_device, to_device, transfer_time, ready_time);
    return Allocation(from_device, start_time, start_time + transfer_time);
}

void ResourceAllocator::add_device(int device_id, int num_executors) {
    resource_manager_.add_device(device_id, num_executors);
}

void ResourceAllocator::add_transfer_resource(int from_device, int to_device, double bandwidth_mbps) {
    resource_manager_.add_transfer_resource(from_device, to_device, bandwidth_mbps);
}

double ResourceAllocator::get_utilization() const {
    return resource_manager_.get_total_utilization();
}

} // namespace graphopt
