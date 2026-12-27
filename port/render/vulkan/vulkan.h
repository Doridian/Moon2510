// The device by Vulkan 1.3 (device.h): what its parts have in common.
//
//   calls.cpp       the library's functions, looked up as it runs
//   start.cpp       the instance, the card, the pipelines; what the checks say
//   surface.cpp     the platform's window as it's drawn on
//   picture.cpp     the picture, passes, reading it back
//   shapes.cpp      the picture of flat shapes, which a pass lays on
//   textures.cpp    textures, and the memory they share (memory_pool.cpp)
//   window.cpp      the picture on the window
#ifndef MOON_RENDER_VULKAN_H
#define MOON_RENDER_VULKAN_H

#include "../device.h"
#include "memory_pool.h"
#include "calls.h"

namespace render {

const VkFormat PICTURE_FORMAT = VK_FORMAT_R8G8B8A8_UNORM;

struct Buffer {
    VkBuffer buffer;
    VkDeviceMemory memory;
    void *mapped;
    VkDeviceSize size, used;
};

struct Image {
    VkImage image;
    VkImageView view;
    VkDeviceMemory memory;              // its own, or 0 if it's a piece of the pool's
    MemoryPool::Piece piece;
};

struct Texture {
    Image image;
    VkDescriptorSet set;
    VkDescriptorPool pool;              // the set's
};

// What's given to the card at once, and what has to stay until it's done with it
struct Submission {
    VkCommandPool pool;
    VkCommandBuffer commands;
    VkFence done;
    bool given;                         // the card may still be at it
    VkSemaphore acquired;               // the window's picture may be drawn on
    Buffer vertices, common;
    VkDescriptorSet common_set;
    Buffer scenes, places, cells;       // for the models
    VkDescriptorSet models_set;
    std::vector<Buffer> uploads;
    std::vector<uint32_t> textures;     // let go of: they go once it's done
    std::vector<uint32_t> models;       // the same
    VkQueryPool times;                  // 0 unless they're asked for (times.h)
    std::vector<Part> parts;            // whose the time is from each of its stamps on; the last is the end's
};

// Models' corners and triangles, one model after the other. A block is filled once, and
// again when the last model in it has gone
struct ModelBlock {
    Buffer buffer;
    int models;
};
struct Model {
    uint32_t block;
    uint32_t first_index, index_count;
    int32_t first_corner;
};

class VulkanDevice : public Device {
public:
    ~VulkanDevice() override;
    bool open(std::string *why);

    std::string name() override;
    bool checked() override { return checks; }
    bool make_picture(Size size, Quality quality) override;
    Quality quality() override { return has; }
    uint32_t make_texture(Size size, int levels, const uint32_t *pixels) override;
    void let_go_texture(uint32_t texture) override;
    uint32_t make_model(const ModelCorner *corners, uint32_t corner_count, const uint32_t *indices,
                        uint32_t index_count) override;
    void let_go_model(uint32_t model) override { waiting_models.push_back(model); }
    bool draw(const Pass &pass) override;
    bool read(int left, int top, Size size, uint32_t *pixels) override;
    bool show(Size window) override;
    void free_textures() override;
    void wait() override;

private:
    enum { SUBMISSIONS = 4, LOOKS = 12, SAMPLINGS = 4, STAMPS = 1024 };

    // start.cpp
    bool make_instance(std::string *why);
    bool make_surface(std::string *why);
    bool choose_card(std::string *why);
    bool make_device();
    bool make_layouts();
    bool make_samplers();
    bool make_submissions();
    bool make_scene_pipelines();
    bool take_quality(Quality wanted);  // the samplers and pipelines made for it, if they aren't
    VkPipeline make_pipeline(VkShaderModule vertex, VkShaderModule fragment, VkPipelineLayout layout,
                             const Look *look, VkFormat format, int samples, bool of_models = false);
    bool make_shown_pipeline(VkFormat format);
    VkShaderModule make_shader(const uint32_t *code, size_t size);

    // picture.cpp
    bool good(VkResult result, const char *what);       // else the card is lost, or as good as that
    int memory_type(uint32_t allowed, VkMemoryPropertyFlags wanted);
    bool make_buffer(Buffer *buffer, VkDeviceSize size, VkBufferUsageFlags usage);
    void drop_buffer(Buffer *buffer);
    bool grow(Buffer *buffer, VkDeviceSize size, VkBufferUsageFlags usage);
    bool give_models(Submission *submission, const Pass &pass);
    void drop_model(uint32_t model);
    bool make_image(Image *image, Size size, int levels, VkFormat format, VkImageUsageFlags usage,
                    VkImageAspectFlags aspect, bool of_pool, int samples = 1);
    void drop_image(Image *image);
    Submission *start_submission();     // the oldest, once it's done
    bool end_submission(Submission *submission, VkSemaphore wait, VkSemaphore signal);
    void finish(Submission *submission);        // what it held given up
    void change(VkCommandBuffer commands, Image *image, VkImageAspectFlags aspect, VkImageLayout from,
                VkImageLayout to, VkPipelineStageFlags2 after, VkAccessFlags2 written,
                VkPipelineStageFlags2 before, VkAccessFlags2 used, int levels = 1);
    void change_picture(VkCommandBuffer commands, VkImageLayout to, VkPipelineStageFlags2 before,
                        VkAccessFlags2 used);
    bool make_attachments(Size size);
    void stamp_time(Submission *submission, Part part);
    void take_times(Submission *submission);
    void bind_common(VkCommandBuffer commands, const Submission *submission, const float *fog_colour,
                     const Pass &pass, VkDeviceSize *place);

    // shapes.cpp
    bool make_shapes_pipeline();
    bool draw_shapes(const Submission *submission, const Pass &pass);   // false: there's no room for their picture

    // textures.cpp
    bool take_set(Texture *texture);
    void drop_texture(uint32_t texture);
    bool upload(Texture *texture, Size size, int levels, const uint32_t *pixels, VkDeviceSize bytes);
    void record_uploads(VkCommandBuffer commands);

    // window.cpp
    bool make_swapchain(Size window);
    void drop_swapchain();

    VkInstance instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkPhysicalDevice card = VK_NULL_HANDLE;
    VkPhysicalDeviceProperties properties = {};
    VkPhysicalDeviceMemoryProperties memories = {};
    uint32_t family = 0;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    bool lost = false;
    bool checks = false;                // the validation layers look on

    VkDescriptorSetLayout picture_layout = VK_NULL_HANDLE, sampler_layout = VK_NULL_HANDLE,
                          common_layout = VK_NULL_HANDLE, models_set_layout = VK_NULL_HANDLE;
    VkPipelineLayout models_layout = VK_NULL_HANDLE;    // the scene's, and the models' buffers
    VkPipelineLayout scene_layout = VK_NULL_HANDLE, shown_layout = VK_NULL_HANDLE;
    VkPipeline looks[LOOKS] = {}, model_looks[LOOKS] = {};
    VkPipeline shown = VK_NULL_HANDLE;
    VkPipeline shape = VK_NULL_HANDLE, shapes_laid = VK_NULL_HANDLE;
    VkPipeline waters[2] = {};                          // without the depth written, and with
    VkSampler samplers[SAMPLINGS + 1] = {};             // the last: the window's
    VkDescriptorSet sampler_sets[SAMPLINGS + 1] = {};
    VkDescriptorPool own_pool = VK_NULL_HANDLE;         // of the sets that are always there
    std::vector<VkDescriptorPool> texture_pools;

    Submission submissions[SUBMISSIONS] = {};
    int last_submission = 0;

    VkFormat depth_format = VK_FORMAT_UNDEFINED;
    VkImageAspectFlags depth_aspect = 0;
    Size picture_size = {0, 0};
    Quality has = {1, 1};
    int most_anisotropy = 1;                            // what the card can
    Image picture = {}, depth = {};
    Image samples = {};                                 // drawn on instead of the picture, if it has several a pixel
    VkImageLayout picture_is = VK_IMAGE_LAYOUT_UNDEFINED;
    VkPipelineStageFlags2 picture_after = 0;            // who had it last,
    VkAccessFlags2 picture_written = 0;                 // and wrote it
    bool depth_made = false;                            // something is in it, and in the samples
    VkDescriptorSet picture_set = VK_NULL_HANDLE;
    Image shapes = {};                                  // as large as the picture, made as there are the first
    VkDescriptorSet shapes_set = VK_NULL_HANDLE;
    Buffer read_back = {};

    MemoryPool pool;
    std::vector<Texture> textures;                      // by their names, less 1
    std::vector<uint32_t> free_names;
    uint32_t white = 0;                                 // the one for draws without a texture
    struct Upload {
        VkBuffer from;
        VkImage image;
        Size size;
        int levels;
        VkDeviceSize place;
    };
    std::vector<Upload> waiting;                        // to be copied before the next pass
    std::vector<Buffer> waiting_buffers;
    std::vector<ModelBlock> model_blocks;
    std::vector<Model> models;                          // by their names, less 1
    std::vector<uint32_t> free_models;
    std::vector<uint32_t> waiting_models;               // let go of since the last pass
    std::vector<uint32_t> waiting_textures;             // let go of since the last pass

    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat swapchain_format = VK_FORMAT_UNDEFINED;
    VkExtent2D swapchain_size = {0, 0};
    std::vector<VkImage> swapchain_images;
    std::vector<VkImageView> swapchain_views;
    std::vector<VkSemaphore> swapchain_drawn;           // one for each, as it's shown
};

}

#endif
