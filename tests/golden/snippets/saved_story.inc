// dsb:saved-story display-status-badge--waiting-for-truck
namespace sample {
static const dsb::ExtraStories<BadgeProps> kSavedDisplayStatusBadgeWaitingForTruck{
    .component = "Display/Status badge",
    .from = "Long text",
    .stories = {{.name = "Waiting for truck",
                 .args = [](BadgeProps& props) {
                   props = {.text = "Waiting for truck", .tone = Tone::Warning};
                 }}},
};
}  // namespace sample
