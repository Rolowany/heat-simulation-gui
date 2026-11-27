#pragma once

struct Frame {
    simulation_steps_index_t step;
    std::vector<simulation_value_t> temperatures;
};

