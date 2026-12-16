// Adapted from the shadcn/ui New York button (MIT).
import type { ComponentProps } from 'react'
import { Slot } from 'radix-ui'
import { cva, type VariantProps } from 'class-variance-authority'
import { clsx } from 'clsx'
import { twMerge } from 'tailwind-merge'
const button = cva(
  'inline-flex shrink-0 items-center justify-center gap-2 rounded-[5px] whitespace-nowrap font-medium transition-colors disabled:opacity-50 disabled:pointer-events-none',
  {
    variants: {
      variant: { default: 'primary', outline: 'bordered', ghost: 'quiet' },
      size: { default: 'btn', icon: 'icon' },
    },
    defaultVariants: { variant: 'outline', size: 'default' },
  },
)
export function Button({
  className,
  variant,
  size,
  asChild,
  ...props
}: ComponentProps<'button'> & VariantProps<typeof button> & { asChild?: boolean }) {
  const Comp = asChild ? Slot.Root : 'button'
  return <Comp className={twMerge(clsx(button({ variant, size }), className))} {...props} />
}
