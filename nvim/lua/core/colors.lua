vim.o.background = "dark"

require("tokyonight").setup({
    style = "night",
    styles = {
        comments = { italic = false },
        keywords = { italic = false },
        functions = { italic = false },
        variables = { italic = false },
    },
    on_highlights = function(highlights, colors)
        for _, group in ipairs({
            "NeoTreeNormal",
            "NeoTreeNormalNC",
            "NeoTreeEndOfBuffer",
        }) do
            highlights[group] = highlights[group] or {}
            highlights[group].bg = colors.bg
        end

        highlights.ColorColumn = { bg = colors.bg_highlight }
    end,
})

vim.cmd.colorscheme("tokyonight-night")
