// Copyright (c) 2024 averne
//
// This file is part of Fizeau.
//
// Fizeau is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 2 of the License, or
// (at your option) any later version.
//
// Fizeau is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with Fizeau.  If not, see <http://www.gnu.org/licenses/>.

#include "gui.hpp"

namespace fz
{

    namespace
    {

        template <typename... Args>
        std::string format(const std::string_view &fmt, Args &&...args)
        {
            std::string str(std::snprintf(nullptr, 0, fmt.data(), args...) + 1, 0);
            std::snprintf(str.data(), str.capacity(), fmt.data(), args...);
            return str;
        }

        bool is_full(const ColorRange &range)
        {
            return (range.lo == MIN_RANGE) && (range.hi == MAX_RANGE);
        }

    } // namespace

    tsl::elm::Element *ErrorGui::createUI()
    {
        auto *frame = new tsl::elm::OverlayFrame("Fizeau", VERSION);

        auto *drawer = new tsl::elm::CustomDrawer([this](tsl::gfx::Renderer *renderer, s32 x, s32 y, s32 w, s32 h)
                                                  {
        renderer->drawString(format("%#x (%04d-%04d)", this->rc, R_MODULE(this->rc) + 2000, R_DESCRIPTION(this->rc)).c_str(),
                                                                     false, x, y +  50, 20, renderer->a(0xffff));
        renderer->drawString("An error occurred",                    false, x, y +  80, 20, renderer->a(0xffff));
        renderer->drawString("Please make sure you are using the",   false, x, y + 110, 20, renderer->a(0xffff));
        renderer->drawString("latest release.",                      false, x, y + 130, 20, renderer->a(0xffff));
        renderer->drawString("Otherwise, make an issue on github:",  false, x, y + 150, 20, renderer->a(0xffff));
        renderer->drawString("https://www.github.com/averne/Fizeau", false, x, y + 170, 18, renderer->a(0xffff)); });

        frame->setContent(drawer);
        return frame;
    }

    FizeauOverlayGui::FizeauOverlayGui()
    {
        tsl::hlp::doWithSmSession([this]
                                  { this->rc = fizeauInitialize(); });
        if (R_FAILED(rc))
            return;

        tsl::hlp::doWithSDCardHandle([this]
                                     { this->config.read(); });

        FizeauProfileId initial_id = this->isExternalMode() ? config.external_profile : config.internal_profile;
        this->updateActiveProfile(initial_id, false);

        this->is_day = Clock::is_in_interval(this->config.profile.dawn_begin, this->config.profile.dusk_begin);
    }

    FizeauOverlayGui::~FizeauOverlayGui()
    {
        tsl::hlp::doWithSDCardHandle([this]
                                     { this->config.write(); });
        fizeauExit();
    }

    tsl::elm::Element *FizeauOverlayGui::createUI()
    {
        auto &settings = this->currentSettings();

        this->info_header = new tsl::elm::CustomDrawer([this](tsl::gfx::Renderer *renderer, s32 x, s32 y, s32 w, s32 h)
                                                       {
        renderer->drawString(format("Editing profile: %u", static_cast<std::uint32_t>(this->config.cur_profile_id) + 1).c_str(),
            false, x, y + 20, 20, renderer->a(0xffff));
        renderer->drawString(format("In period: %s", this->is_day ? "day" : "night").c_str(),
            false, x, y + 45, 20, renderer->a(0xffff)); });

        this->active_button = new tsl::elm::ListItem("Correction active");
        this->active_button->setClickListener([this](std::uint64_t keys)
                                              {
        if (keys & HidNpadButton_A) {
            this->config.active ^= 1;
            this->rc = fizeauSetIsActive(this->config.active);
            this->active_button->setValue(this->config.active ? "Active": "Inactive");
            return true;
        }
        return false; });
        this->active_button->setValue(this->config.active ? "Active" : "Inactive");

        this->apply_button = new tsl::elm::ListItem("Apply settings");
        this->apply_button->setClickListener([this](std::uint64_t keys)
                                             {
        if (keys & HidNpadButton_A) { this->rc = this->config.apply(); return true; }   
        return false; });

        static bool enable_extra_hot_temps = false;
        if (settings.temperature > D65_TEMP)
            enable_extra_hot_temps = true;
        int max_t = enable_extra_hot_temps ? MAX_TEMP : D65_TEMP;

        this->temp_slider = new tsl::elm::TrackBar("");
        this->temp_slider->setProgress(toPercent(settings.temperature, MIN_TEMP, max_t));
        this->temp_slider->setClickListener([&, this, max_t](u64 keys)
                                            {
        if (keys & HidNpadButton_Y) {
            this->temp_slider->setProgress(toPercent(DEFAULT_TEMP, MIN_TEMP, max_t));
            this->currentSettings().temperature = DEFAULT_TEMP;
            return true;
        }
        return false; });
        this->temp_slider->setValueChangedListener([this, max_t](u8 val)
                                                   { this->currentSettings().temperature = fromPercent(val, MIN_TEMP, max_t); });

        this->sat_slider = new tsl::elm::TrackBar("");
        this->sat_slider->setProgress(toPercent(settings.saturation, MIN_SAT, MAX_SAT));
        this->sat_slider->setClickListener([this](u64 keys)
                                           {
        if (keys & HidNpadButton_Y) {
            this->sat_slider->setProgress(toPercent(DEFAULT_SAT, MIN_SAT, MAX_SAT));
            this->currentSettings().saturation = DEFAULT_SAT;
            return true;
        }
        return false; });
        this->sat_slider->setValueChangedListener([this](u8 val)
                                                  { this->currentSettings().saturation = fromPercent(val, MIN_SAT, MAX_SAT); });

        this->hue_slider = new tsl::elm::TrackBar("");
        this->hue_slider->setProgress(toPercent(settings.hue, MIN_HUE, MAX_HUE));
        this->hue_slider->setClickListener([this](u64 keys)
                                           {
        if (keys & HidNpadButton_Y) {
            this->hue_slider->setProgress(toPercent(DEFAULT_HUE, MIN_HUE, MAX_HUE));
            this->currentSettings().hue = DEFAULT_HUE;
            return true;
        }
        return false; });
        this->hue_slider->setValueChangedListener([this](u8 val)
                                                  { this->currentSettings().hue = fromPercent(val, MIN_HUE, MAX_HUE); });

        this->components_bar = new tsl::elm::NamedStepTrackBar("", {"None", "R", "G", "RG", "B", "RB", "GB", "All"});
        this->components_bar->setProgress(static_cast<u8>(this->config.profile.components));
        this->components_bar->setValueChangedListener([this](u8 val)
                                                      { this->config.profile.components = static_cast<Component>(val); });

        this->filter_bar = new tsl::elm::NamedStepTrackBar("", {"None", "Red", "Green", "Blue"});
        this->filter_bar->setProgress((this->config.profile.filter == Component_None) ? 0 : std::countr_zero(static_cast<u32>(this->config.profile.filter)) + 1);
        this->filter_bar->setValueChangedListener([this](u8 val)
                                                  { this->config.profile.filter = static_cast<Component>(val ? BIT(val - 1) : val); });

        auto setupSlider = [&](tsl::elm::TrackBar *&slider, auto &member, auto min, auto max, auto def)
        {
            slider = new tsl::elm::TrackBar("");
            slider->setProgress(toPercent(member, min, max));

            slider->setClickListener([this, &member, slider, min, max, def](u64 keys)
                                     {
        if (keys & HidNpadButton_Y) {
            slider->setProgress(toPercent(def, min, max));
            member = def;
            return true;
        }
        return false; });

            slider->setValueChangedListener([this, &member, min, max](u8 val)
                                            { member = fromPercent(val, min, max); });
        };

        setupSlider(this->contrast_slider, settings.contrast, MIN_CONTRAST, MAX_CONTRAST, DEFAULT_CONTRAST);
        setupSlider(this->gamma_slider, settings.gamma, MIN_GAMMA, MAX_GAMMA, DEFAULT_GAMMA);
        setupSlider(this->luma_slider, settings.luminance, MIN_LUMA, MAX_LUMA, DEFAULT_LUMA);

        this->range_button = new tsl::elm::ListItem("Color range");
        this->range_button->setClickListener([this](u64 keys)
                                             {
        if (keys & HidNpadButton_A) {
            auto &s = this->currentSettings();
            
            if (is_full(s.range)) {
                s.range = DEFAULT_LIMITED_RANGE;
            } else {
                s.range = DEFAULT_RANGE;
            }
            
            this->range_button->setValue(is_full(s.range) ? "Full" : "Limited");
            return true;
        }
        return false; });

        this->range_button->setValue(is_full(settings.range) ? "Full" : "Limited");

        // headers
        this->temp_header = new tsl::elm::CategoryHeader("");
        this->sat_header = new tsl::elm::CategoryHeader("");
        this->hue_header = new tsl::elm::CategoryHeader("");
        this->components_header = new tsl::elm::CategoryHeader("Components");
        this->filter_header = new tsl::elm::CategoryHeader("Filter");
        this->contrast_header = new tsl::elm::CategoryHeader("");
        this->gamma_header = new tsl::elm::CategoryHeader("");
        this->luma_header = new tsl::elm::CategoryHeader("");

        auto *frame = new tsl::elm::OverlayFrame("Fizeau", VERSION "-" COMMIT);
        auto *list = new tsl::elm::List();

        // profile selector
        this->profile_header = new tsl::elm::CategoryHeader("Selected Profile: 1");
        this->profile_selector = new tsl::elm::StepTrackBar("", 4);
        this->profile_selector->setProgress(static_cast<u8>(this->config.cur_profile_id));
        this->profile_selector->setValueChangedListener([this](u8 val)
                                                        {
            this->updateActiveProfile(static_cast<FizeauProfileId>(val), true);
            this->refreshUI();
            this->rc = this->config.apply(); });

        auto *save_button = new tsl::elm::ListItem("Set as default profile");
        save_button->setClickListener([this](u64 keys)
                                      {
        if (keys & HidNpadButton_A) {
            // This helper now handles checking Performance Mode and 
            // assigning cur_profile_id to either the internal or external slot.
            this->updateActiveProfile(this->config.cur_profile_id, true);

            // Apply changes and persist to SD card
            this->config.apply(); 
            tsl::hlp::doWithSDCardHandle([this] { 
                this->config.write(); 
            });
            
            return true;
        }
        return false; });

        // construct GUI
        list->addItem(this->info_header, 60);
        list->addItem(this->profile_header);
        list->addItem(this->profile_selector);
        list->addItem(this->active_button);
        list->addItem(this->apply_button);
        list->addItem(this->temp_header);
        list->addItem(this->temp_slider);
        list->addItem(this->sat_header);
        list->addItem(this->sat_slider);
        list->addItem(this->hue_header);
        list->addItem(this->hue_slider);
        list->addItem(this->components_header);
        list->addItem(this->components_bar);
        list->addItem(this->filter_header);
        list->addItem(this->filter_bar);

        list->addItem(this->contrast_header);
        list->addItem(this->contrast_slider);
        list->addItem(this->gamma_header);
        list->addItem(this->gamma_slider);
        list->addItem(this->luma_header);
        list->addItem(this->luma_slider);
        list->addItem(this->range_button);
        list->addItem(save_button);

        frame->setContent(list);
        return frame;
    }

    void FizeauOverlayGui::refreshHeaders()
    {
        auto &set = (this->is_day ? this->config.profile.day_settings : this->config.profile.night_settings);

        this->profile_header->setText(format("Selected Profile: %u", (u32)this->config.cur_profile_id + 1));
        this->temp_header->setText(format("Temperature: %u°K", set.temperature));
        this->sat_header->setText(format("Saturation: %.2f", set.saturation));
        this->hue_header->setText(format("Hue: %.2f", set.hue));
        this->contrast_header->setText(format("Contrast: %.2f", set.contrast));
        this->gamma_header->setText(format("Gamma: %.2f", set.gamma));
        this->luma_header->setText(format("Luminance: %.2f", set.luminance));
    }

    void FizeauOverlayGui::update()
    {
        if (R_FAILED(this->rc))
            tsl::changeTo<ErrorGui>(this->rc);

        this->is_day = Clock::is_in_interval(this->config.profile.dawn_begin, this->config.profile.dusk_begin);
        this->refreshHeaders();
    }

    FizeauSettings &FizeauOverlayGui::currentSettings()
    {
        return this->is_day ? this->config.profile.day_settings : this->config.profile.night_settings;
    }

    bool FizeauOverlayGui::isExternalMode() // external == docked
    {
        ApmPerformanceMode mode;
        if (R_SUCCEEDED(apmGetPerformanceMode(&mode)))
        {
            return mode != ApmPerformanceMode_Normal;
        }
        return false;
    }

    void FizeauOverlayGui::updateActiveProfile(FizeauProfileId id, bool save_to_slots)
    {
        bool is_ext = this->isExternalMode();

        if (save_to_slots)
            (is_ext ? this->config.external_profile : this->config.internal_profile) = id;

        this->config.open_profile(id);
        fizeauSetActiveProfileId(is_ext, id);
    }

    void FizeauOverlayGui::refreshUI()
    {
        auto &s = this->currentSettings();

        // Update all sliders to match the currently loaded profile
        this->temp_slider->setProgress(toPercent(s.temperature, MIN_TEMP, MAX_TEMP));
        this->sat_slider->setProgress(toPercent(s.saturation, MIN_SAT, MAX_SAT));
        this->hue_slider->setProgress(toPercent(s.hue, MIN_HUE, MAX_HUE));
        this->contrast_slider->setProgress(toPercent(s.contrast, MIN_CONTRAST, MAX_CONTRAST));
        this->gamma_slider->setProgress(toPercent(s.gamma, MIN_GAMMA, MAX_GAMMA));
        this->luma_slider->setProgress(toPercent(s.luminance, MIN_LUMA, MAX_LUMA));

        this->range_button->setValue(is_full(s.range) ? "Full" : "Limited");
        this->components_bar->setProgress(static_cast<u8>(this->config.profile.components));
        this->filter_bar->setProgress((this->config.profile.filter == Component_None) ? 0 : std::countr_zero(static_cast<u32>(this->config.profile.filter)) + 1);

        this->refreshHeaders();
    }
} // namespace fz
