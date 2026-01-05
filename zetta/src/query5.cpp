#include "query5.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <mutex>
#include <algorithm>
#include <cstring>
#include <unordered_map>
#include <unordered_set>
#include <chrono>
#include <iomanip>

// ============================================================================
// OPTIMIZED DATA STRUCTURES (Internal use only - for performance)
// ============================================================================
// These structs are used internally for optimized processing while maintaining
// the required interface (vector<map<string, string>>) for compatibility

struct Customer {
    int c_custkey;
    int c_nationkey;
};

struct Order {
    int o_orderkey;
    int o_custkey;
    std::string o_orderdate;  // Format: YYYY-MM-DD
};

struct LineItem {
    int l_orderkey;
    int l_suppkey;
    double l_extendedprice;
    double l_discount;
};

struct Supplier {
    int s_suppkey;
    int s_nationkey;
};

struct Nation {
    int n_nationkey;
    std::string n_name;
    int n_regionkey;
};

struct Region {
    int r_regionkey;
    std::string r_name;
};

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

// Split a string by delimiter
std::vector<std::string> split(const std::string& s, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(s);
    while (std::getline(tokenStream, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}

// Parse date string (YYYY-MM-DD) to comparable format
int parseDate(const std::string& dateStr) {
    // Convert YYYY-MM-DD to YYYYMMDD for easy comparison
    if (dateStr.length() >= 10) {
        std::string clean = dateStr.substr(0, 10);
        clean.erase(std::remove(clean.begin(), clean.end(), '-'), clean.end());
        return std::stoi(clean);
    }
    return 0;
}

// Compare dates (returns true if date1 >= date2)
bool dateGreaterOrEqual(const std::string& date1, const std::string& date2) {
    return parseDate(date1) >= parseDate(date2);
}

// Compare dates (returns true if date1 < date2)
bool dateLessThan(const std::string& date1, const std::string& date2) {
    return parseDate(date1) < parseDate(date2);
}

// ============================================================================
// CONVERSION FUNCTIONS (Maps to Structs)
// ============================================================================

std::vector<Customer> convertCustomers(const std::vector<std::map<std::string, std::string>>& customer_data) {
    std::vector<Customer> customers;
    for (const auto& row : customer_data) {
        Customer c;
        c.c_custkey = std::stoi(row.at("c_custkey"));
        c.c_nationkey = std::stoi(row.at("c_nationkey"));
        customers.push_back(c);
    }
    return customers;
}

std::vector<Order> convertOrders(const std::vector<std::map<std::string, std::string>>& orders_data) {
    std::vector<Order> orders;
    for (const auto& row : orders_data) {
        Order o;
        o.o_orderkey = std::stoi(row.at("o_orderkey"));
        o.o_custkey = std::stoi(row.at("o_custkey"));
        o.o_orderdate = row.at("o_orderdate");
        orders.push_back(o);
    }
    return orders;
}

std::vector<LineItem> convertLineItems(const std::vector<std::map<std::string, std::string>>& lineitem_data) {
    std::vector<LineItem> lineitems;
    for (const auto& row : lineitem_data) {
        LineItem l;
        l.l_orderkey = std::stoi(row.at("l_orderkey"));
        l.l_suppkey = std::stoi(row.at("l_suppkey"));
        l.l_extendedprice = std::stod(row.at("l_extendedprice"));
        l.l_discount = std::stod(row.at("l_discount"));
        lineitems.push_back(l);
    }
    return lineitems;
}

std::vector<Supplier> convertSuppliers(const std::vector<std::map<std::string, std::string>>& supplier_data) {
    std::vector<Supplier> suppliers;
    for (const auto& row : supplier_data) {
        Supplier s;
        s.s_suppkey = std::stoi(row.at("s_suppkey"));
        s.s_nationkey = std::stoi(row.at("s_nationkey"));
        suppliers.push_back(s);
    }
    return suppliers;
}

std::vector<Nation> convertNations(const std::vector<std::map<std::string, std::string>>& nation_data) {
    std::vector<Nation> nations;
    for (const auto& row : nation_data) {
        Nation n;
        n.n_nationkey = std::stoi(row.at("n_nationkey"));
        n.n_name = row.at("n_name");
        n.n_regionkey = std::stoi(row.at("n_regionkey"));
        nations.push_back(n);
    }
    return nations;
}

std::vector<Region> convertRegions(const std::vector<std::map<std::string, std::string>>& region_data) {
    std::vector<Region> regions;
    for (const auto& row : region_data) {
        Region r;
        r.r_regionkey = std::stoi(row.at("r_regionkey"));
        r.r_name = row.at("r_name");
        regions.push_back(r);
    }
    return regions;
}

// ============================================================================
// FUNCTION IMPLEMENTATIONS
// ============================================================================

// Function to parse command line arguments
bool parseArgs(int argc, char* argv[], std::string& r_name, std::string& start_date, std::string& end_date, int& num_threads, std::string& table_path, std::string& result_path) {
    for (int i = 1; i < argc; i += 2) {
        if (i + 1 >= argc) {
            std::cerr << "Missing value for argument: " << argv[i] << std::endl;
            return false;
        }
        
        if (strcmp(argv[i], "--r_name") == 0) {
            r_name = argv[i + 1];
        } else if (strcmp(argv[i], "--start_date") == 0) {
            start_date = argv[i + 1];
        } else if (strcmp(argv[i], "--end_date") == 0) {
            end_date = argv[i + 1];
        } else if (strcmp(argv[i], "--threads") == 0) {
            num_threads = std::stoi(argv[i + 1]);
            if (num_threads < 1) {
                std::cerr << "Number of threads must be at least 1" << std::endl;
                return false;
            }
        } else if (strcmp(argv[i], "--table_path") == 0) {
            table_path = argv[i + 1];
        } else if (strcmp(argv[i], "--result_path") == 0) {
            result_path = argv[i + 1];
        } else {
            std::cerr << "Unknown argument: " << argv[i] << std::endl;
            return false;
        }
    }
    
    // Validate required arguments
    if (r_name.empty() || start_date.empty() || end_date.empty() || table_path.empty() || result_path.empty()) {
        std::cerr << "Missing required arguments" << std::endl;
    return false;
}

    return true;
}

// Optimized helper to parse a field from pipe-delimited line
inline std::string parseField(const char*& pos, const char* end) {
    const char* start = pos;
    while (pos < end && *pos != '|') {
        ++pos;
    }
    std::string field(start, pos - start);
    if (pos < end) ++pos; // skip '|'
    return field;
}

// Optimized table reader - reads directly into maps but much faster
// Now with early filtering to dramatically reduce data volume
bool readTPCHData(const std::string& table_path, const std::string& r_name, const std::string& start_date, const std::string& end_date,
                  std::vector<std::map<std::string, std::string>>& customer_data, 
                  std::vector<std::map<std::string, std::string>>& orders_data, 
                  std::vector<std::map<std::string, std::string>>& lineitem_data, 
                  std::vector<std::map<std::string, std::string>>& supplier_data, 
                  std::vector<std::map<std::string, std::string>>& nation_data, 
                  std::vector<std::map<std::string, std::string>>& region_data) {
    
    // Store parameters in local variables for lambda captures
    const std::string& region_name = r_name;
    const std::string& start_date_str = start_date;
    const std::string& end_date_str = end_date;
    
    // TPCH table column names (in order)
    std::vector<std::string> customer_cols = {"c_custkey", "c_name", "c_address", "c_nationkey", "c_phone", "c_acctbal", "c_mktsegment", "c_comment"};
    std::vector<std::string> orders_cols = {"o_orderkey", "o_custkey", "o_orderstatus", "o_totalprice", "o_orderdate", "o_orderpriority", "o_clerk", "o_shippriority", "o_comment"};
    std::vector<std::string> lineitem_cols = {"l_orderkey", "l_partkey", "l_suppkey", "l_linenumber", "l_quantity", "l_extendedprice", "l_discount", "l_tax", "l_returnflag", "l_linestatus", "l_shipdate", "l_commitdate", "l_receiptdate", "l_shipinstruct", "l_shipmode", "l_comment"};
    std::vector<std::string> supplier_cols = {"s_suppkey", "s_name", "s_address", "s_nationkey", "s_phone", "s_acctbal", "s_comment"};
    std::vector<std::string> nation_cols = {"n_nationkey", "n_name", "n_regionkey", "n_comment"};
    std::vector<std::string> region_cols = {"r_regionkey", "r_name", "r_comment"};
    
    // Optimized helper lambda - uses faster parsing
    auto readTable = [](const std::string& filepath, const std::vector<std::string>& columns, std::vector<std::map<std::string, std::string>>& data) -> bool {
        std::ifstream file(filepath, std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "Failed to open file: " << filepath << std::endl;
            return false;
        }
        
        // Reserve space for better performance (estimate based on file size)
        file.seekg(0, std::ios::end);
        size_t fileSize = file.tellg();
        file.seekg(0, std::ios::beg);
        
        // Estimate rows (rough estimate: ~100 bytes per row average)
        size_t estimatedRows = fileSize / 100;
        data.reserve(estimatedRows > 1000000 ? 1000000 : estimatedRows);
        
        std::string line;
        line.reserve(512); // Reserve space for line
        
        size_t lineCount = 0;
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            
            // Remove trailing '|' if present
            if (line.back() == '|') {
                line.pop_back();
            }
            
            // Fast parsing using direct pointer manipulation
            const char* pos = line.c_str();
            const char* end = pos + line.length();
            
            std::map<std::string, std::string> row;
            for (size_t i = 0; i < columns.size() && pos < end; ++i) {
                std::string field = parseField(pos, end);
                row[columns[i]] = std::move(field);
            }
            
            if (row.size() == columns.size()) {
                data.push_back(std::move(row));
            }
            
            ++lineCount;
            if (lineCount % 1000000 == 0) {
                std::cout << "  Read " << (lineCount / 1000000) << "M rows from " << filepath.substr(filepath.find_last_of("/\\") + 1) << "..." << std::endl;
            }
        }
        
        file.close();
        return true;
    };
    
    // Helper to build file path (handle both / and \)
    auto buildPath = [](const std::string& base, const std::string& file) -> std::string {
        if (base.empty()) return file;
        char sep = (base.back() == '/' || base.back() == '\\') ? '\0' : '/';
        if (sep == '\0') return base + file;
        return base + sep + file;
    };
    
    // OPTIMIZATION: Read in order and filter early to reduce data volume
    // Step 1: Read region first (tiny file)
    std::cout << "Reading region.tbl..." << std::endl;
    bool success = readTable(buildPath(table_path, "region.tbl"), region_cols, region_data);
    if (!success) return false;
    
    // Step 2: Find target region and read nations (filter by region)
    int target_regionkey = -1;
    for (const auto& row : region_data) {
        if (row.at("r_name") == region_name) {
            target_regionkey = std::stoi(row.at("r_regionkey"));
            break;
        }
    }
    
    if (target_regionkey == -1) {
        std::cerr << "Region " << region_name << " not found!" << std::endl;
        return false;
    }
    
    std::cout << "Reading nation.tbl (filtering by region)..." << std::endl;
    success = readTable(buildPath(table_path, "nation.tbl"), nation_cols, nation_data);
    if (!success) return false;
    
    // Filter nations by region
    std::unordered_set<int> valid_nationkeys;
    std::vector<std::map<std::string, std::string>> filtered_nations;
    for (const auto& row : nation_data) {
        if (std::stoi(row.at("n_regionkey")) == target_regionkey) {
            valid_nationkeys.insert(std::stoi(row.at("n_nationkey")));
            filtered_nations.push_back(row);
        }
    }
    nation_data = std::move(filtered_nations);
    std::cout << "  Filtered to " << nation_data.size() << " nations in ASIA" << std::endl;
    
    // Step 3: Read customers first (filter by ASIA nations) - needed to filter orders
    std::cout << "Reading customer.tbl (filtering by ASIA nations)..." << std::endl;
    auto readCustomersFiltered = [&valid_nationkeys, &customer_data, &customer_cols, &region_name](const std::string& filepath) -> bool {
        std::ifstream file(filepath, std::ios::binary);
        if (!file.is_open()) return false;
        
        std::string line;
        line.reserve(512);
        size_t keptCount = 0;
        
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            if (line.back() == '|') line.pop_back();
            
            const char* pos = line.c_str();
            const char* end = pos + line.length();
            
            // Skip to nationkey (field 3)
            for (int i = 0; i < 3 && pos < end; ++i) parseField(pos, end);
            std::string nationkey_str = parseField(pos, end);
            int nationkey = std::stoi(nationkey_str);
            
            if (valid_nationkeys.count(nationkey)) {
                pos = line.c_str();
                std::map<std::string, std::string> row;
                for (size_t i = 0; i < customer_cols.size() && pos < end; ++i) {
                    std::string field = parseField(pos, end);
                    row[customer_cols[i]] = std::move(field);
                }
                if (row.size() == customer_cols.size()) {
                    customer_data.push_back(std::move(row));
                    keptCount++;
                }
            }
        }
        file.close();
        std::cout << "  Kept " << keptCount << " customers from " << region_name << std::endl;
        return true;
    };
    
    success = readCustomersFiltered(buildPath(table_path, "customer.tbl"));
    if (!success) return false;
    
    // Build set of valid customer keys for order filtering
    std::unordered_set<int> valid_custkeys;
    for (const auto& row : customer_data) {
        valid_custkeys.insert(std::stoi(row.at("c_custkey")));
    }
    
    // Step 4: Read orders and filter by date AND customer nation
    std::cout << "Reading orders.tbl (filtering by date " << start_date_str << " to " << end_date_str << " and ASIA customers)..." << std::endl;
    int startDateInt = parseDate(start_date_str);
    int endDateInt = parseDate(end_date_str);
    
    auto readOrdersFiltered = [&orders_data, &orders_cols, startDateInt, endDateInt, &valid_custkeys](const std::string& filepath) -> bool {
        std::ifstream file(filepath, std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "Failed to open file: " << filepath << std::endl;
    return false;
        }
        
        std::string line;
        line.reserve(512);
        size_t lineCount = 0;
        size_t keptCount = 0;
        
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            if (line.back() == '|') line.pop_back();
            
            const char* pos = line.c_str();
            const char* end = pos + line.length();
            
            // Parse orderkey (field 0)
            std::string orderkey_str = parseField(pos, end);
            // Parse custkey (field 1)
            std::string custkey_str = parseField(pos, end);
            int custkey = std::stoi(custkey_str);
            // Skip fields until orderdate (field 4)
            parseField(pos, end); // skip orderstatus (field 2)
            parseField(pos, end); // skip totalprice (field 3)
            std::string orderdate = parseField(pos, end);
            
            // Check date filter AND customer nation filter
            int orderDateInt = parseDate(orderdate);
            if (orderDateInt >= startDateInt && orderDateInt < endDateInt && valid_custkeys.count(custkey)) {
                // Re-parse the whole line to get all fields
                pos = line.c_str();
                std::map<std::string, std::string> row;
                for (size_t i = 0; i < orders_cols.size() && pos < end; ++i) {
                    std::string field = parseField(pos, end);
                    row[orders_cols[i]] = std::move(field);
                }
                if (row.size() == orders_cols.size()) {
                    orders_data.push_back(std::move(row));
                    keptCount++;
                }
            }
            
            ++lineCount;
            if (lineCount % 1000000 == 0) {
                std::cout << "  Processed " << (lineCount / 1000000) << "M orders, kept " << keptCount << std::endl;
            }
        }
        
        file.close();
        std::cout << "  Kept " << keptCount << " orders out of " << lineCount << " total" << std::endl;
        return true;
    };
    
    success = readOrdersFiltered(buildPath(table_path, "orders.tbl"));
    if (!success) return false;
    
    // Build set of valid orderkeys for lineitem filtering
    std::unordered_set<int> valid_orderkeys;
    for (const auto& row : orders_data) {
        valid_orderkeys.insert(std::stoi(row.at("o_orderkey")));
    }
    
    std::cout << "Reading supplier.tbl (filtering by ASIA nations)..." << std::endl;
    auto readSuppliersFiltered = [&valid_nationkeys, &supplier_data, &supplier_cols, &region_name](const std::string& filepath) -> bool {
        std::ifstream file(filepath, std::ios::binary);
        if (!file.is_open()) return false;
        
        std::string line;
        line.reserve(512);
        size_t keptCount = 0;
        
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            if (line.back() == '|') line.pop_back();
            
            const char* pos = line.c_str();
            const char* end = pos + line.length();
            
            // Skip to nationkey (field 3)
            for (int i = 0; i < 3 && pos < end; ++i) parseField(pos, end);
            std::string nationkey_str = parseField(pos, end);
            int nationkey = std::stoi(nationkey_str);
            
            if (valid_nationkeys.count(nationkey)) {
                pos = line.c_str();
                std::map<std::string, std::string> row;
                for (size_t i = 0; i < supplier_cols.size() && pos < end; ++i) {
                    std::string field = parseField(pos, end);
                    row[supplier_cols[i]] = std::move(field);
                }
                if (row.size() == supplier_cols.size()) {
                    supplier_data.push_back(std::move(row));
                    keptCount++;
                }
            }
        }
        file.close();
        std::cout << "  Kept " << keptCount << " suppliers from " << region_name << std::endl;
        return true;
    };
    
    success = readSuppliersFiltered(buildPath(table_path, "supplier.tbl"));
    if (!success) return false;
    
    // Build set of valid supplier keys for lineitem filtering
    std::unordered_set<int> valid_suppkeys;
    for (const auto& row : supplier_data) {
        valid_suppkeys.insert(std::stoi(row.at("s_suppkey")));
    }
    
    // Step 5: Read lineitems (filter by valid orderkeys AND valid suppliers) - this is the big one
    std::cout << "Reading lineitem.tbl (filtering by valid orders and ASIA suppliers)..." << std::endl;
    auto readLineItemsFiltered = [&valid_orderkeys, &valid_suppkeys, &lineitem_data, &lineitem_cols](const std::string& filepath) -> bool {
        std::ifstream file(filepath, std::ios::binary);
        if (!file.is_open()) return false;
        
        std::string line;
        line.reserve(512);
        size_t lineCount = 0;
        size_t keptCount = 0;
        
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            if (line.back() == '|') line.pop_back();
            
            const char* pos = line.c_str();
            const char* end = pos + line.length();
            
            // Parse orderkey (field 0) - first field
            std::string orderkey_str = parseField(pos, end);
            int orderkey = std::stoi(orderkey_str);
            
            // Skip to suppkey (field 2)
            parseField(pos, end); // skip partkey (field 1)
            std::string suppkey_str = parseField(pos, end);
            int suppkey = std::stoi(suppkey_str);
            
            // Only keep if orderkey is in our valid set AND supplier is from ASIA
            if (valid_orderkeys.count(orderkey) && valid_suppkeys.count(suppkey)) {
                pos = line.c_str();
                std::map<std::string, std::string> row;
                for (size_t i = 0; i < lineitem_cols.size() && pos < end; ++i) {
                    std::string field = parseField(pos, end);
                    row[lineitem_cols[i]] = std::move(field);
                }
                if (row.size() == lineitem_cols.size()) {
                    lineitem_data.push_back(std::move(row));
                    keptCount++;
                }
            }
            
            ++lineCount;
            if (lineCount % 5000000 == 0) {
                std::cout << "  Processed " << (lineCount / 1000000) << "M lineitems, kept " << (keptCount / 1000000) << "M" << std::endl;
            }
        }
        
        file.close();
        std::cout << "  Kept " << keptCount << " lineitems out of " << lineCount << " total" << std::endl;
        return true;
    };
    
    success = readLineItemsFiltered(buildPath(table_path, "lineitem.tbl"));
    
    return success;
}

// Function to execute TPCH Query 5 using multithreading
bool executeQuery5(const std::string& r_name, const std::string& start_date, const std::string& end_date, int num_threads, const std::vector<std::map<std::string, std::string>>& customer_data, const std::vector<std::map<std::string, std::string>>& orders_data, const std::vector<std::map<std::string, std::string>>& lineitem_data, const std::vector<std::map<std::string, std::string>>& supplier_data, const std::vector<std::map<std::string, std::string>>& nation_data, const std::vector<std::map<std::string, std::string>>& region_data, std::map<std::string, double>& results) {
    
    // Convert to optimized structs for better performance
    std::vector<Customer> customers = convertCustomers(customer_data);
    std::vector<Order> orders = convertOrders(orders_data);
    std::vector<LineItem> lineitems = convertLineItems(lineitem_data);
    std::vector<Supplier> suppliers = convertSuppliers(supplier_data);
    std::vector<Nation> nations = convertNations(nation_data);
    std::vector<Region> regions = convertRegions(region_data);
    
    // Build hash maps for efficient lookups
    std::unordered_map<int, int> customer_nation_map;  // c_custkey -> c_nationkey
    for (const auto& c : customers) {
        customer_nation_map[c.c_custkey] = c.c_nationkey;
    }
    
    std::unordered_map<int, std::string> order_date_map;  // o_orderkey -> o_orderdate
    std::unordered_map<int, int> order_cust_map;  // o_orderkey -> o_custkey
    for (const auto& o : orders) {
        order_date_map[o.o_orderkey] = o.o_orderdate;
        order_cust_map[o.o_orderkey] = o.o_custkey;
    }
    
    std::unordered_map<int, int> supplier_nation_map;  // s_suppkey -> s_nationkey
    for (const auto& s : suppliers) {
        supplier_nation_map[s.s_suppkey] = s.s_nationkey;
    }
    
    std::unordered_map<int, Nation> nation_map;  // n_nationkey -> Nation
    for (const auto& n : nations) {
        nation_map[n.n_nationkey] = n;
    }
    
    // Find target region
    int target_regionkey = -1;
    for (const auto& r : regions) {
        if (r.r_name == r_name) {
            target_regionkey = r.r_regionkey;
            break;
        }
    }
    
    if (target_regionkey == -1) {
        std::cerr << "Region not found: " << r_name << std::endl;
    return false;
    }
    
    // Filter nations by region
    std::unordered_map<int, std::string> valid_nations;  // n_nationkey -> n_name
    for (const auto& n : nations) {
        if (n.n_regionkey == target_regionkey) {
            valid_nations[n.n_nationkey] = n.n_name;
        }
    }
    
    // OPTIMIZATION: Use vector of thread-local results to reduce mutex contention
    // Each thread gets its own result map, then we merge at the end (no locking needed)
    std::vector<std::map<std::string, double>> thread_local_results(num_threads);
    
    // Worker function for processing lineitems
    auto worker = [&](int thread_id, int start_idx, int end_idx) {
        std::map<std::string, double>& local_results = thread_local_results[thread_id];
        
        for (int i = start_idx; i < end_idx; ++i) {
            const LineItem& li = lineitems[i];
            
            // All lineitems should already have valid orderkeys and suppkeys from readTPCHData
            // But we still need to verify the joins match the SQL query exactly
            
            // Get order info (order should exist since we filtered by valid_orderkeys)
            auto order_cust_it = order_cust_map.find(li.l_orderkey);
            if (order_cust_it == order_cust_map.end()) continue;  // Safety check
            
            int custkey = order_cust_it->second;
            
            // Get customer nationkey (customer should exist since we filtered by valid_custkeys)
            auto cust_nation_it = customer_nation_map.find(custkey);
            if (cust_nation_it == customer_nation_map.end()) continue;  // Safety check
            
            int customer_nationkey = cust_nation_it->second;
            
            // Get supplier nationkey (supplier should exist since we filtered by valid_suppkeys)
            auto supp_nation_it = supplier_nation_map.find(li.l_suppkey);
            if (supp_nation_it == supplier_nation_map.end()) continue;  // Safety check
            
            int supplier_nationkey = supp_nation_it->second;
            
            // CRITICAL: Check if customer and supplier are from same nation (c_nationkey = s_nationkey)
            // This is the key join condition from the SQL query
            if (customer_nationkey != supplier_nationkey) continue;
            
            // Verify nation is in ASIA region (should already be filtered, but double-check)
            auto nation_name_it = valid_nations.find(supplier_nationkey);
            if (nation_name_it == valid_nations.end()) continue;  // Safety check
            
            std::string nation_name = nation_name_it->second;
            
            // Calculate revenue: l_extendedprice * (1 - l_discount)
            double revenue = li.l_extendedprice * (1.0 - li.l_discount);
            local_results[nation_name] += revenue;
        }
    };
    
    // Distribute work among threads
    int total_lineitems = lineitems.size();
    
    // OPTIMIZATION: For small datasets, use fewer threads to reduce overhead
    if (total_lineitems < 10000 && num_threads > 1) {
        num_threads = 1;  // Too small for effective parallelization
    }
    
    int items_per_thread = total_lineitems / num_threads;
    
    std::vector<std::thread> threads;
    threads.reserve(num_threads);  // Pre-allocate to avoid reallocation
    
    // Launch threads
    for (int t = 0; t < num_threads; ++t) {
        int start_idx = t * items_per_thread;
        int end_idx = (t == num_threads - 1) ? total_lineitems : (t + 1) * items_per_thread;
        threads.emplace_back(worker, t, start_idx, end_idx);
    }
    
    // Wait for all threads to complete
    for (auto& thread : threads) {
        thread.join();
    }
    
    // Merge all thread-local results into final results (no locking needed - all threads done)
    for (int t = 0; t < num_threads; ++t) {
        for (const auto& pair : thread_local_results[t]) {
            results[pair.first] += pair.second;
        }
    }
    
    return true;
}

// Function to output results to the specified path
bool outputResults(const std::string& result_path, const std::map<std::string, double>& results) {
    std::ofstream file(result_path);
    if (!file.is_open()) {
        std::cerr << "Failed to open result file: " << result_path << std::endl;
    return false;
    }
    
    // Convert map to vector and sort by revenue (descending)
    std::vector<std::pair<std::string, double>> sorted_results;
    for (const auto& pair : results) {
        sorted_results.push_back(pair);
    }
    
    std::sort(sorted_results.begin(), sorted_results.end(), 
        [](const std::pair<std::string, double>& a, const std::pair<std::string, double>& b) {
            return a.second > b.second;  // Sort by revenue descending
        });
    
    // Write results
    for (const auto& pair : sorted_results) {
        file << pair.first << "\t" << std::fixed << std::setprecision(2) << pair.second << std::endl;
    }
    
    file.close();
    return true;
} 